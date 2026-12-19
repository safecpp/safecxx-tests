//! Runs Polonius on the facts the Safe C++ fork writes with
//! `-fsafecxx-polonius-facts=<dir>`, and compares its verdict for each
//! function with the fork's.
//!
//! Usage: polonius-check DIR...
//!
//! Each DIR is searched for function directories (those holding
//! `function.txt`). For each function this prints one line:
//!
//!   STATUS <TAB> function <TAB> where <TAB> details
//!
//! STATUS is one of
//!   ok        the fork and Polonius agree;
//!   missed    Polonius finds an error the fork does not: a candidate
//!             soundness hole (or a fault in the facts);
//!   nll       the fork finds an error that precise Polonius does not, but
//!             location-insensitive Polonius does: the expected gap between
//!             an NLL checker and Polonius (NLL problem case 3);
//!   extra     the fork finds an error that even location-insensitive
//!             Polonius does not: a candidate false positive.
//!
//! Loan errors are compared by the source locations of the points where they
//! are found, because the fork reports an access once per location. Errors
//! between universal regions are compared as pairs, after dropping the pairs
//! that follow from another one, as the fork does.

use polonius_engine::{Algorithm, AllFacts, Atom, FactTypes, Output};
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Path, PathBuf};
use std::process::ExitCode;

macro_rules! atom {
    ($name:ident) => {
        #[derive(Copy, Clone, Debug, PartialEq, Eq, PartialOrd, Ord, Hash)]
        struct $name(u32);
        impl From<usize> for $name {
            fn from(i: usize) -> Self {
                $name(i as u32)
            }
        }
        impl From<$name> for usize {
            fn from(a: $name) -> usize {
                a.0 as usize
            }
        }
        impl Atom for $name {
            fn index(self) -> usize {
                self.0 as usize
            }
        }
    };
}
atom!(Origin);
atom!(Loan);
atom!(Point);
atom!(Variable);
atom!(MovePath);

#[derive(Copy, Clone, Debug)]
struct Facts;
impl FactTypes for Facts {
    type Origin = Origin;
    type Loan = Loan;
    type Point = Point;
    type Variable = Variable;
    type Path = MovePath;
}

/// The rows of one relation: each a list of numbers.
fn read_relation(dir: &Path, name: &str) -> Result<Vec<Vec<u32>>, String> {
    let path = dir.join(format!("{name}.facts"));
    let text = fs::read_to_string(&path).map_err(|e| format!("{}: {e}", path.display()))?;
    text.lines()
        .filter(|l| !l.is_empty())
        .map(|l| {
            l.split('\t')
                .map(|f| f.parse::<u32>().map_err(|e| format!("{}: {e}", path.display())))
                .collect()
        })
        .collect()
}

fn rows2<A: From<usize>, B: From<usize>>(rows: &[Vec<u32>]) -> Vec<(A, B)> {
    rows.iter()
        .map(|r| (A::from(r[0] as usize), B::from(r[1] as usize)))
        .collect()
}

fn rows3<A: From<usize>, B: From<usize>, C: From<usize>>(rows: &[Vec<u32>]) -> Vec<(A, B, C)> {
    rows.iter()
        .map(|r| {
            (
                A::from(r[0] as usize),
                B::from(r[1] as usize),
                C::from(r[2] as usize),
            )
        })
        .collect()
}

fn load_facts(dir: &Path) -> Result<AllFacts<Facts>, String> {
    let r = |name: &str| read_relation(dir, name);
    let mut f = AllFacts::<Facts>::default();
    f.loan_issued_at = rows3(&r("loan_issued_at")?);
    f.universal_region = r("universal_region")?
        .iter()
        .map(|row| Origin(row[0]))
        .collect();
    f.cfg_edge = rows2(&r("cfg_edge")?);
    f.loan_killed_at = rows2(&r("loan_killed_at")?);
    f.subset_base = rows3(&r("subset_base")?);
    f.loan_invalidated_at = rows2(&r("loan_invalidated_at")?);
    f.var_used_at = rows2(&r("var_used_at")?);
    f.var_defined_at = rows2(&r("var_defined_at")?);
    f.var_dropped_at = rows2(&r("var_dropped_at")?);
    f.use_of_var_derefs_origin = rows2(&r("use_of_var_derefs_origin")?);
    f.drop_of_var_derefs_origin = rows2(&r("drop_of_var_derefs_origin")?);
    f.path_is_var = rows2(&r("path_is_var")?);
    f.path_assigned_at_base = rows2(&r("path_assigned_at_base")?);
    f.path_moved_at_base = rows2(&r("path_moved_at_base")?);
    f.known_placeholder_subset = rows2(&r("known_placeholder_subset")?);
    f.placeholder = rows2(&r("placeholder")?);
    Ok(f)
}

/// The fork's point numbers (half the Polonius point) and their locations.
fn read_point_locs(dir: &Path) -> Result<BTreeMap<u32, String>, String> {
    let path = dir.join("point_locs.txt");
    let text = fs::read_to_string(&path).map_err(|e| format!("{}: {e}", path.display()))?;
    let mut locs = BTreeMap::new();
    for line in text.lines() {
        if let Some((p, loc)) = line.split_once('\t') {
            let p: u32 = p.parse().map_err(|e| format!("{}: {e}", path.display()))?;
            locs.insert(p, loc.to_string());
        }
    }
    Ok(locs)
}

/// The pairs that do not follow from another pair of the set: (u, v) follows
/// from (u, w) when w is known to outlive v and v is not known to outlive w.
fn reduce(
    pairs: &BTreeSet<(u32, u32)>,
    known: &BTreeSet<(u32, u32)>,
) -> BTreeSet<(u32, u32)> {
    let outlives = |a: u32, b: u32| a == b || known.contains(&(a, b));
    pairs
        .iter()
        .copied()
        .filter(|&(u, v)| {
            !pairs
                .iter()
                .any(|&(u2, w)| u2 == u && w != v && outlives(w, v) && !outlives(v, w))
        })
        .collect()
}

struct Verdict {
    status: &'static str,
    details: String,
}

fn check_function(dir: &Path) -> Result<Verdict, String> {
    let facts = load_facts(dir)?;
    let locs = read_point_locs(dir)?;
    let loc_of = |p: u32| locs.get(&(p / 2)).cloned().unwrap_or_else(|| format!("point {p}"));
    let names: BTreeMap<u32, String> = fs::read_to_string(dir.join("origins.txt"))
        .unwrap_or_default()
        .lines()
        .filter_map(|l| l.split_once('\t'))
        .filter_map(|(o, n)| o.parse().ok().map(|o: u32| (o, n.to_string())))
        .collect();
    let name_of = |o: u32| names.get(&o).cloned().unwrap_or_else(|| format!("'{o}"));

    let naive = Output::compute(&facts, Algorithm::Naive, false);
    let insensitive = Output::compute(&facts, Algorithm::LocationInsensitive, false);

    let error_locs = |out: &Output<Facts>| -> BTreeSet<String> {
        out.errors.keys().map(|p| loc_of(p.0)).collect()
    };
    let naive_locs = error_locs(&naive);
    let insensitive_locs = error_locs(&insensitive);
    let fork_locs: BTreeSet<String> = read_relation(dir, "fork_loan_errors")?
        .iter()
        .map(|r| loc_of(r[0]))
        .collect();

    let known: BTreeSet<(u32, u32)> = facts
        .known_placeholder_subset
        .iter()
        .map(|(a, b)| (a.0, b.0))
        .collect();
    let subset_pairs = |out: &Output<Facts>| -> BTreeSet<(u32, u32)> {
        out.subset_errors
            .values()
            .flat_map(|s| s.iter().map(|(a, b)| (a.0, b.0)))
            .collect()
    };
    let naive_pairs = subset_pairs(&naive);
    let naive_reduced = reduce(&naive_pairs, &known);
    let fork_pairs: BTreeSet<(u32, u32)> = read_relation(dir, "fork_subset_errors")?
        .iter()
        .map(|r| (r[0], r[1]))
        .collect();

    let missed: Vec<String> = naive_locs
        .difference(&fork_locs)
        .map(|l| format!("loan error at {l}"))
        .chain(
            naive_reduced
                .difference(&fork_pairs)
                .map(|&(a, b)| format!("{} must outlive {}", name_of(a), name_of(b))),
        )
        .collect();
    let extra_locs: Vec<&String> = fork_locs.difference(&naive_locs).collect();
    let extra_pairs: Vec<(u32, u32)> = fork_pairs.difference(&naive_pairs).copied().collect();
    let beyond: Vec<String> = extra_locs
        .iter()
        .filter(|l| !insensitive_locs.contains(**l))
        .map(|l| format!("loan error at {l}"))
        .chain(
            extra_pairs
                .iter()
                .map(|&(a, b)| format!("{} must outlive {}", name_of(a), name_of(b))),
        )
        .collect();
    let nll: Vec<String> = extra_locs
        .iter()
        .filter(|l| insensitive_locs.contains(**l))
        .map(|l| format!("loan error at {l}"))
        .collect();

    Ok(if !missed.is_empty() {
        Verdict { status: "missed", details: missed.join("; ") }
    } else if !beyond.is_empty() {
        Verdict { status: "extra", details: beyond.join("; ") }
    } else if !nll.is_empty() {
        Verdict { status: "nll", details: nll.join("; ") }
    } else {
        let n = fork_locs.len() + fork_pairs.len();
        Verdict {
            status: "ok",
            details: if n == 0 { "no errors".into() } else { format!("{n} errors, the same") },
        }
    })
}

fn function_dirs(root: &Path, out: &mut Vec<PathBuf>) -> std::io::Result<()> {
    if root.join("function.txt").is_file() {
        out.push(root.to_path_buf());
        return Ok(());
    }
    let mut entries: Vec<_> = fs::read_dir(root)?.collect::<Result<_, _>>()?;
    entries.sort_by_key(|e| e.path());
    for e in entries {
        if e.file_type()?.is_dir() {
            function_dirs(&e.path(), out)?;
        }
    }
    Ok(())
}

fn main() -> ExitCode {
    let roots: Vec<PathBuf> = std::env::args().skip(1).map(PathBuf::from).collect();
    if roots.is_empty() {
        eprintln!("usage: polonius-check DIR...");
        return ExitCode::from(2);
    }
    let mut dirs = Vec::new();
    for root in &roots {
        if let Err(e) = function_dirs(root, &mut dirs) {
            eprintln!("error: {}: {e}", root.display());
            return ExitCode::from(2);
        }
    }
    let mut failed = false;
    for dir in &dirs {
        let function = fs::read_to_string(dir.join("function.txt"))
            .unwrap_or_default()
            .trim_end()
            .replace('\t', " at ");
        match check_function(dir) {
            Ok(v) => {
                failed |= v.status == "missed";
                println!("{}\t{}\t{}\t{}", v.status, function, dir.display(), v.details);
            }
            Err(e) => {
                failed = true;
                println!("error\t{}\t{}\t{}", function, dir.display(), e);
            }
        }
    }
    if failed {
        ExitCode::from(1)
    } else {
        ExitCode::SUCCESS
    }
}
