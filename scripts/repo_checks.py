#!/usr/bin/env python3
"""Screen tracked Git trees; no network, writes, or claim of legal/security clearance."""
import argparse
import json
import re
import subprocess
from pathlib import PurePosixPath
from urllib.parse import unquote, urlsplit

MAX_BYTES = 1024 * 1024
DENIED_DIRS = {
    "local", "game-inputs", "generated-retail", "retail", "game-assets",
    "extracted", "roms", "disc-cache", "disc_cache", "third_party",
    "build", "out", "dist", "cmakefiles", "output_overlay", "output_ovl",
    "local_source_catalogues", ".venv", "__pycache__", "migration-backup",
}
DENIED_SUFFIXES = {
    ".iso", ".cso", ".chd", ".cue", ".bin", ".elf", ".velf", ".self",
    ".vpk", ".suprx", ".skprx", ".zip", ".7z", ".tar", ".gz", ".tgz",
    ".o", ".obj", ".a", ".so", ".dll", ".dylib", ".exe", ".pem", ".key",
    ".p12", ".pfx", ".map",
}
SECRET_PATTERNS = {
    "private-key marker": re.compile(r"-----BEGIN (?:[A-Z0-9]+ )*PRIVATE KEY-----"),
    "GitHub token pattern": re.compile(r"\b(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{30,})\b"),
    "AWS access key pattern": re.compile(r"\b(?:AKIA|ASIA)[A-Z0-9]{16}\b"),
    "credential URL": re.compile(r"https?://[^/\s:@]+:[^/\s@]+@"),
}
LINK = re.compile(r"(?<!!)\[[^\]\n]+\]\(([^)\s]+)(?:\s+[^)]*)?\)")
FENCE = re.compile(r"^\s{0,3}(\x60{3,}|~{3,})")


def git(*args):
    return subprocess.check_output(["git", *args])


def path_problem(path):
    p = PurePosixPath(path.lower())
    parts = p.parts
    if any(x in DENIED_DIRS or x.startswith(("build-", "cmake-build-")) for x in parts[:-1]):
        return "excluded directory"
    if "upstream/reference" in "/".join(parts) or "migration/history/" in "/".join(parts):
        return "excluded archive/reference tree"
    if p.suffix in DENIED_SUFFIXES:
        return "excluded file extension"
    if p.name == ".env" or p.name.startswith(".env.") or p.name in {"id_rsa", "id_ed25519", "credentials.json"}:
        return "credential filename"
    if any(ord(ch) < 32 for ch in path):
        return "control character in path"
    return None


def content_problem(raw):
    if len(raw) > MAX_BYTES:
        return "file exceeds 1 MiB screening limit"
    if b"\0" in raw:
        return "NUL/binary marker"
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        return "not UTF-8 text"
    for name, pattern in SECRET_PATTERNS.items():
        if pattern.search(text):
            return name
    return None


def tree_entries(rev):
    for record in git("ls-tree", "-r", "-z", rev).split(b"\0"):
        if not record:
            continue
        metadata, path = record.split(b"\t", 1)
        mode, kind, oid = metadata.decode("ascii").split()
        yield path.decode("utf-8"), mode, kind, oid


def audit(revisions):
    errors = []
    seen = {}
    for rev in revisions:
        for path, mode, kind, oid in tree_entries(rev):
            reason = path_problem(path)
            if reason:
                errors.append((rev, path, reason))
                continue
            if kind != "blob" or mode not in {"100644", "100755"}:
                errors.append((rev, path, "unexpected Git mode/type"))
                continue
            if oid not in seen:
                size = int(git("cat-file", "-s", oid))
                seen[oid] = "file exceeds 1 MiB screening limit" if size > MAX_BYTES else content_problem(git("cat-file", "blob", oid))
            if seen[oid]:
                errors.append((rev, path, seen[oid]))
    return errors


def link_targets(text):
    fence = None
    for number, line in enumerate(text.splitlines(), 1):
        match = FENCE.match(line)
        if match:
            mark = match.group(1)
            if fence is None:
                fence = mark
            elif mark[0] == fence[0] and len(mark) >= len(fence):
                fence = None
            continue
        if fence is None:
            for match in LINK.finditer(line):
                yield number, match.group(1)


def missing_links(path, text, paths):
    errors = []
    for line, target in link_targets(text):
        try:
            u = urlsplit(target)
        except ValueError:
            errors.append((line, "malformed link"))
            continue
        if u.scheme or u.netloc or not u.path:
            continue
        dest = unquote(u.path)
        parts = [] if dest.startswith("/") else list(PurePosixPath(path).parent.parts)
        escaped = False
        for part in dest.split("/"):
            if part in ("", "."):
                continue
            if part == "..":
                if not parts:
                    escaped = True
                    break
                parts.pop()
            else:
                parts.append(part)
        resolved = "/".join(parts)
        if escaped or (resolved and resolved not in paths and not any(p.startswith(resolved + "/") for p in paths)):
            errors.append((line, "missing tracked relative link target"))
    return errors


def check_docs(rev):
    entries = {p: oid for p, mode, kind, oid in tree_entries(rev) if kind == "blob" and mode in {"100644", "100755"}}
    errors = []
    for path, oid in entries.items():
        if path.endswith(".md") and not path.startswith("LICENSES/"):
            text = git("cat-file", "blob", oid).decode("utf-8")
            errors.extend((rev, f"{path}:{line}", reason) for line, reason in missing_links(path, text, entries))
        if path.startswith(".github/ISSUE_TEMPLATE/") and path.endswith(".yml"):
            try:
                form = json.loads(git("cat-file", "blob", oid))
                assert isinstance(form["name"], str) and form["name"]
                assert isinstance(form["description"], str) and form["description"]
                assert isinstance(form["body"], list) and form["body"]
                ids = set()
                for field in form["body"]:
                    assert field["type"] in {"textarea", "input"}
                    assert re.fullmatch(r"[A-Za-z0-9_-]+", field["id"])
                    assert field["id"] not in ids
                    ids.add(field["id"])
                    assert field["attributes"]["label"]
                    assert isinstance(field["validations"]["required"], bool)
            except (ValueError, KeyError, TypeError, AssertionError):
                errors.append((rev, path, "invalid V1 JSON-compatible issue form"))
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--head", default="HEAD")
    parser.add_argument("--base", help="Also scan every commit reachable from head but not base")
    args = parser.parse_args()
    head = git("rev-parse", "--verify", args.head + "^{commit}").decode().strip()
    revisions = [head]
    if args.base:
        base = git("rev-parse", "--verify", args.base + "^{commit}").decode().strip()
        revisions.extend(git("rev-list", head, "--not", base).decode().splitlines())
    revisions = list(dict.fromkeys(revisions))
    errors = audit(revisions)
    if not errors:
        errors = check_docs(head)
    for rev, path, reason in errors:
        # Do not print matching source lines or token contents.
        print(f"FAIL {rev[:12]} {path!r}: {reason}")
    print(f"Repository screening: {len(revisions)} tree(s), {len(errors)} finding(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
