"""Create and verify a portable release ZIP; never overwrite existing archives."""
import hashlib,sys,zipfile
from pathlib import Path
root=Path(sys.argv[1]).resolve();output=Path(sys.argv[2]).resolve()
assert (root/"Windows"/"DEFECT.exe").is_file(),root
assert not output.exists() and not output.with_suffix(".zip.sha256").exists(),output
assert root not in output.parents,"Archive must be outside the build directory"
paths=sorted(p for p in root.rglob("*") if p.is_file() and "Saved" not in p.relative_to(root).parts)
def digest(handle):
    h=hashlib.sha256()
    while data:=handle.read(1024*1024):h.update(data)
    return h.hexdigest()
with zipfile.ZipFile(output,"x",compression=zipfile.ZIP_DEFLATED,compresslevel=4,allowZip64=True) as archive:
    for path in paths: archive.write(path,path.relative_to(root).as_posix())
with zipfile.ZipFile(output) as archive:
    assert set(archive.namelist())=={p.relative_to(root).as_posix() for p in paths}
    for path in paths:
        with path.open("rb") as source, archive.open(path.relative_to(root).as_posix()) as packed:
            assert digest(source)==digest(packed),path
with output.open("rb") as f:sha=digest(f)
output.with_suffix(".zip.sha256").write_text(sha+"  "+output.name+"\n",encoding="utf-8")
print(f"DEFECT_ARCHIVE_VERIFIED: {len(paths)} files, {output.stat().st_size} bytes, SHA256={sha}")