#!/usr/bin/env python3
"""Genera un ZIP de fuentes desde una selección explícita del proyecto."""

import argparse
import hashlib
import subprocess
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from zipfile import ZIP_DEFLATED, ZipFile


ROOT = Path(__file__).resolve().parents[1]
CODE_REFERENCE = "90f41a7fce09e1bcc20d13d24e41e387308cc051"
DIRECTORIES = {
    "App", "Core", "Drivers", "Middlewares", "codigoPlaca1", "codigoPlaca2",
    "tests", "tools", ".settings", ".vscode",
}
ROOT_FILES = {".project", ".cproject", ".mxproject", "LEEME_ENTREGA.txt"}
GENERATED_SUFFIXES = {
    ".pyc", ".pyo", ".o", ".d", ".su", ".cyclo", ".elf", ".map",
    ".list", ".bin", ".hex", ".log", ".exe", ".obj",
}


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args])


def selected(name):
    path = PurePosixPath(name)
    if any(part in {"__pycache__", ".local", "build"} for part in path.parts):
        return False
    if path.suffix.lower() in GENERATED_SUFFIXES:
        return False
    if len(path.parts) == 1:
        return name in ROOT_FILES or path.suffix in {".launch", ".cfg", ".ioc", ".ld"}
    return path.parts[0] in DIRECTORIES and name != ".vscode/settings.json"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=ROOT / "entrega")
    args = parser.parse_args()
    revision = git("rev-parse", "HEAD").decode().strip()
    # Git supplies tracked paths and nonignored new files; never recurse through
    # the working directory or package arbitrary local documents.
    candidates = git("ls-files", "--cached", "--others", "--exclude-standard", "-z")
    names = sorted({name.decode("utf-8") for name in candidates.split(b"\0")
                    if name and selected(name.decode("utf-8"))})
    required = {".project", ".cproject", "AutoFW1.ioc", "STM32F103C8TX_FLASH.ld",
                "Core/Src/main.c", "App/Src/app.c", "tools/build.ps1",
                "LEEME_ENTREGA.txt"}
    missing = required.difference(names)
    if missing:
        raise SystemExit("Faltan archivos necesarios: " + ", ".join(sorted(missing)))
    contents = {}
    for name in names:
        source = ROOT / name
        if source.is_symlink() or not source.resolve().is_relative_to(ROOT):
            raise SystemExit("Ruta no permitida: " + name)
        contents[name] = source.read_bytes()

    changed = set(git("diff", "--name-only", "HEAD", "-z").decode().split("\0"))
    changed.update(git("ls-files", "--others", "--exclude-standard", "-z").decode().split("\0"))
    packaged_changes = sorted(changed.intersection(names))
    now = datetime.now(timezone.utc)
    version = [
        "AUTONODE FW - IDENTIFICACIÓN DE ENTREGA",
        "Commit base del paquete: " + revision,
        "Referencia funcional: " + CODE_REFERENCE + " (Version Final)",
        "Generado (UTC): " + now.isoformat(timespec="seconds"),
        "Archivos seleccionados con cambios locales: " + str(len(packaged_changes)),
        *packaged_changes,
        "",
        "Los hashes del manifiesto identifican el contenido exacto empaquetado.",
        "Las evidencias de banco están en la sección Pruebas del repositorio.",
        "No se incluyen documentos personales ni compilaciones anteriores.",
    ]
    contents["VERSION_ENTREGA.txt"] = ("\n".join(version) + "\n").encode("utf-8")
    manifest = "".join(f"{digest(contents[name])}  {name}\n" for name in sorted(contents))
    contents["MANIFIESTO_SHA256.txt"] = manifest.encode("utf-8")
    output = args.output_dir.resolve()
    output.mkdir(parents=True, exist_ok=True)
    target = output / f"AutoFW1_Codigo_{now:%Y-%m-%d}_{revision[:7]}.zip"
    if target.exists():
        raise SystemExit("El ZIP ya existe; usar otra carpeta de salida: " + str(target))
    with ZipFile(target, "x", compression=ZIP_DEFLATED) as archive:
        for name, data in sorted(contents.items()):
            archive.writestr("AutoFW1/" + name, data)
    # Reopen the final artifact and verify every archived byte, not only its CRC.
    with ZipFile(target) as archive:
        if archive.testzip() is not None:
            raise SystemExit("Falló la comprobación CRC del ZIP")
        if len(archive.namelist()) != len(contents):
            raise SystemExit("Cantidad de archivos inesperada")
        for name, data in contents.items():
            if archive.read("AutoFW1/" + name) != data:
                raise SystemExit("Contenido inesperado en el ZIP: " + name)
    summary = (
        f"Archivo: {target.name}\nCommit base: {revision}\n"
        f"Referencia funcional: {CODE_REFERENCE}\nArchivos: {len(contents)}\n"
        f"SHA-256 del ZIP: {digest(target.read_bytes())}\n"
        f"Archivos empaquetados con cambios locales: {len(packaged_changes)}\n"
        "Verificación CRC y contenido: correcta.\n"
    )
    target.with_suffix(".txt").write_text(summary, encoding="utf-8")
    print(summary, end="")
    print("Ubicación: " + str(target))


if __name__ == "__main__":
    main()
