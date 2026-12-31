use std::env;
use std::path::{Path, PathBuf};

fn find_lib_in_dir(dir: &Path, explicit_name: Option<&str>, prefer_core: bool) -> Option<String> {
    let names: Vec<&str> = match explicit_name {
        Some(n) => vec![n],
        None if prefer_core => vec!["stratos_core"],
        None => vec!["stratos", "stratos_blood"],
    };
    let target_os = env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    for name in names {
        let candidates: Vec<String> = match target_os.as_str() {
            "windows" => vec![
                format!("{name}.lib"),
                format!("lib{name}.dll.a"),
                format!("{name}.dll"),
            ],
            "macos" => vec![format!("lib{name}.dylib"), format!("lib{name}.a")],
            _ => vec![format!("lib{name}.so"), format!("lib{name}.a")],
        };
        for file in candidates {
            if dir.join(&file).is_file() {
                return Some(name.to_string());
            }
        }
    }
    None
}

fn main() {
    println!("cargo:rerun-if-env-changed=STRATOS_LIB_DIR");
    println!("cargo:rerun-if-env-changed=STRATOS_LIB_NAME");
    println!("cargo:rerun-if-env-changed=STRATOS_TIER");

    let manifest_dir = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap_or_default());
    let explicit_name = env::var("STRATOS_LIB_NAME").ok().filter(|s| !s.is_empty());
    let prefer_core = env::var("CARGO_FEATURE_CORE").is_ok()
        || env::var("STRATOS_TIER").map(|v| v.eq_ignore_ascii_case("core")).unwrap_or(false);

    let mut search_dirs: Vec<PathBuf> = Vec::new();
    if let Ok(dir) = env::var("STRATOS_LIB_DIR") {
        if !dir.is_empty() {
            search_dirs.push(PathBuf::from(dir));
        }
    }
    search_dirs.push(manifest_dir.clone());
    if let Some(p) = manifest_dir.parent() {
        search_dirs.push(p.to_path_buf());
        if let Some(pp) = p.parent() {
            search_dirs.push(pp.join("build"));
            search_dirs.push(pp.to_path_buf());
        }
    }

    let target_os = env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    let mut chosen: Option<(PathBuf, String)> = None;
    for dir in &search_dirs {
        if let Some(name) = find_lib_in_dir(dir, explicit_name.as_deref(), prefer_core) {
            let abs = dir.canonicalize().unwrap_or_else(|_| dir.clone());
            chosen = Some((abs, name));
            break;
        }
    }

    match chosen {
        Some((dir, lib_name)) => {
            println!("cargo:rustc-link-search=native={}", dir.display());
            println!("cargo:rustc-link-lib=dylib={lib_name}");
            if target_os == "linux" || target_os == "macos" {
                println!("cargo:rustc-link-arg=-Wl,-rpath,{}", dir.display());
            }
        }
        None => {
            let lib_name = explicit_name
                .unwrap_or_else(|| if prefer_core { "stratos_core" } else { "stratos" }.to_string());
            println!("cargo:rustc-link-lib=dylib={lib_name}");
        }
    }
}
