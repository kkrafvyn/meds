"""Pinned dependency acquisition and 78-product coverage validation.

Source acquisition does not enable firmware features, provision keys or flash.
Existing repositories with tracked modifications are never reset or replaced.
"""
import argparse
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def git(path, *args, required=True):
    result = subprocess.run(
        ["git", "-C", str(path), *args], capture_output=True, text=True
    )
    if required and result.returncode:
        raise RuntimeError(result.stderr.strip() or result.stdout.strip())
    return result


def load():
    lock = json.loads((ROOT / "libraries/zephyr-lock.json").read_text(encoding="utf-8"))
    catalog = json.loads((ROOT / "libraries/catalogue.json").read_text(encoding="utf-8"))
    return lock, catalog


def validate(lock, catalog):
    contracts = json.loads(
        (ROOT / "docs/products/product_contracts_v1.json").read_text(encoding="utf-8")
    )
    ids = [p["product_id"] for p in catalog["products"]]
    if len(ids) != 78 or len(set(ids)) != 78:
        raise ValueError("Expected exactly 78 unique product mappings")
    if set(ids) != {p["product_id"] for p in contracts["products"]}:
        raise ValueError("Library mapping and contract IDs differ")
    packages = {p["id"]: p for p in catalog["packages"]}
    if len(packages) != len(catalog["packages"]):
        raise ValueError("Duplicate package IDs")
    projects = {p["name"] for p in lock["projects"]}
    if len(projects) != len(lock["projects"]):
        raise ValueError("Duplicate external project names")
    manifest = json.loads((ROOT / "west.yml").read_text(encoding="utf-8"))["manifest"]
    zephyr = manifest["projects"][0]
    if (zephyr["name"], zephyr["url"], zephyr["revision"]) != (
        lock["zephyr"]["name"], lock["zephyr"]["url"], lock["zephyr"]["revision"]
    ) or set(zephyr["import"]["name-allowlist"]) != projects:
        raise ValueError("Project manifest and library lock differ")
    for p in [lock["zephyr"], *lock["projects"]]:
        if not re.fullmatch(r"[0-9a-f]{40}", p["revision"]):
            raise ValueError(f"Unpinned repository: {p['name']}")
        if not p["url"].startswith("https://github.com/zephyrproject-rtos/"):
            raise ValueError(f"Repository URL requires review: {p['name']}")
        relative = Path(p["path"])
        if relative.is_absolute() or ".." in relative.parts:
            raise ValueError("Dependency path must stay within its workspace")
    for package in packages.values():
        if not set(package["west_projects"]) <= projects:
            raise ValueError(f"Unknown west project in {package['id']}")
    contract_by_id = {p["product_id"]: p for p in contracts["products"]}
    for product in catalog["products"]:
        required = set(product["required_packages"])
        if not required or not (required | set(product["optional_packages"])) <= packages.keys():
            raise ValueError(f"Invalid package mapping: {product['product_id']}")
        if required != set(contract_by_id[product["product_id"]]["software_dependencies"]):
            raise ValueError(f"Contract dependency drift: {product['product_id']}")
    for bundle in lock["bundles"].values():
        if not set(bundle) <= projects:
            raise ValueError("Bundle references an unknown repository")
    return {"products": len(ids), "packages": len(packages), "external_projects": len(projects)}


def inspect(workspace, project):
    path = workspace / project["path"]
    result = dict(project, installed=False, matches_lock=False, tracked_changes=False)
    if not (path / ".git").exists():
        return result
    head = git(path, "rev-parse", "HEAD", required=False)
    if head.returncode:
        return result
    result.update(
        installed=True,
        actual_revision=head.stdout.strip(),
        matches_lock=head.stdout.strip() == project["revision"],
        tracked_changes=bool(git(path, "status", "--porcelain", "--untracked-files=no").stdout.strip()),
        license_files=[p.name for p in path.iterdir() if p.is_file() and p.name.lower().startswith(("license", "copying"))],
    )
    return result


def sync(workspace, project):
    path = workspace / project["path"]
    state = inspect(workspace, project)
    if state["tracked_changes"]:
        raise RuntimeError(f"Preserved modified repository; review before sync: {path}")
    if state["matches_lock"]:
        return state
    if not (path / ".git").exists():
        if path.exists() and any(path.iterdir()):
            raise RuntimeError(f"Preserved non-repository content at {path}")
        path.mkdir(parents=True, exist_ok=True)
        git(path, "init")
    # Exact commit fetch avoids dependence on branch tips and shallow-ref discovery.
    git(path, "fetch", "--depth=1", project["url"], project["revision"])
    git(path, "switch", "--detach", project["revision"])
    state = inspect(workspace, project)
    if not state["matches_lock"]:
        raise RuntimeError(f"Dependency revision mismatch after fetch: {project['name']}")
    return state


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["validate", "status", "sync", "check"])
    parser.add_argument("--workspace", type=Path, default=Path.home() / "mdp-zephyr")
    parser.add_argument("--bundle", action="append", default=[])
    parser.add_argument("--all-source", action="store_true")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    lock, catalog = load()
    coverage = validate(lock, catalog)
    report = {"coverage": coverage, "enabled_features_changed": False, "flashed": False}
    failed = False
    if args.action != "validate":
        bundles = args.bundle or ["core"]
        unknown = set(bundles) - lock["bundles"].keys()
        if unknown:
            parser.error(f"Unknown bundles: {sorted(unknown)}")
        names = {p["name"] for p in lock["projects"]} if args.all_source else {
            name for bundle in bundles for name in lock["bundles"][bundle]
        }
        report["workspace"] = str(args.workspace.resolve())
        report["repositories"] = []
        for project in [lock["zephyr"], *[p for p in lock["projects"] if p["name"] in names]]:
            try:
                # Preserve the existing Zephyr tree; syncing its version is a separate migration.
                state = sync(args.workspace, project) if args.action == "sync" and project["name"] != "zephyr" else inspect(args.workspace, project)
                report["repositories"].append(state)
                failed |= not state["matches_lock"] or state["tracked_changes"]
            except (OSError, RuntimeError) as error:
                report["repositories"].append({"name": project["name"], "error": str(error)})
                failed = True
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))
    if args.action in {"sync", "check"} and failed:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
