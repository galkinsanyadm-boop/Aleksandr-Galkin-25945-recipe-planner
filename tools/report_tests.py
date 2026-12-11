import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET


METRICS = ("lines", "functions", "branches")


def llvm_tool(name):
    executable = shutil.which(name)
    if executable:
        return [executable]
    if sys.platform == "darwin" and shutil.which("xcrun"):
        return ["xcrun", name]
    raise FileNotFoundError(f"Не найден {name}.")


def add_summary(parent, metrics):
    summary = ET.SubElement(parent, "summary")
    for name in METRICS:
        total = metrics[name]["count"]
        covered = metrics[name]["covered"]
        percent = 100 * covered / total if total else 0
        ET.SubElement(summary, name, count=str(total), covered=str(covered),
                      percent=f"{percent:.2f}")


def write_coverage_xml(data, project_dir, report_path):
    source_dir = project_dir / "src"
    files = {}
    for item in data["files"]:
        path = Path(item["filename"]).resolve()
        if path.is_relative_to(source_dir):
            files[path] = item
    if source_dir / "main.cpp" not in files:
        raise RuntimeError("В данных покрытия отсутствует src/main.cpp.")

    totals = {name: {"count": 0, "covered": 0} for name in METRICS}
    for item in files.values():
        for name in METRICS:
            totals[name]["count"] += item["summary"][name]["count"]
            totals[name]["covered"] += item["summary"][name]["covered"]

    functions_by_file = {path: [] for path in files}
    for function in data["functions"]:
        path = Path(function["filenames"][0]).resolve()
        if path in functions_by_file:
            functions_by_file[path].append(function)

    root = ET.Element("coverage")
    add_summary(root, totals)
    for path, item in sorted(files.items()):
        file = ET.SubElement(root, "file", path=path.relative_to(project_dir).as_posix())
        add_summary(file, item["summary"])

        functions = ET.SubElement(file, "functions")
        for function in functions_by_file[path]:
            line = function["regions"][0][0]
            ET.SubElement(functions, "function", name=function["name"],
                          line=str(line), count=str(function["count"]))

        branches = ET.SubElement(file, "branches")
        for branch in item["branches"]:
            line, column, end_line, end_column, true_count, false_count = branch[:6]
            ET.SubElement(branches, "branch", line=str(line), column=str(column),
                          end_line=str(end_line), end_column=str(end_column),
                          true_count=str(true_count), false_count=str(false_count))

    ET.indent(root)
    ET.ElementTree(root).write(report_path, encoding="utf-8", xml_declaration=True)


def run_reports(build_dir, project_dir):
    test_binary = build_dir / "recipe_tests"
    app_binary = build_dir / "recipe_planner"
    if sys.platform == "darwin":
        app_binary = build_dir / "recipe_planner.app/Contents/MacOS/recipe_planner"
    for binary in (test_binary, app_binary):
        if not binary.is_file():
            raise FileNotFoundError(f"Не найден исполняемый файл {binary}.")

    profdata_tool = llvm_tool("llvm-profdata")
    cov_tool = llvm_tool("llvm-cov")
    report_dir = project_dir / "reports"
    report_dir.mkdir(exist_ok=True)
    tests_report = report_dir / "tests.xml"

    with tempfile.TemporaryDirectory(prefix="recipe-planner-coverage-") as temporary_dir:
        profile_dir = Path(temporary_dir)
        env = os.environ.copy()
        env["LLVM_PROFILE_FILE"] = str(profile_dir / "%p-%m.profraw")
        subprocess.run(["ctest", "--test-dir", str(build_dir), "--output-on-failure", "--no-tests=error",
                        "--output-junit", str(tests_report)], env=env, check=True)
        tests = ET.parse(tests_report)
        tests.getroot().attrib.pop("hostname", None)
        tests.write(tests_report, encoding="utf-8", xml_declaration=True)
        profiles = sorted(profile_dir.glob("*.profraw"))
        if not profiles:
            raise RuntimeError("Профили не созданы. Соберите проект с ENABLE_COVERAGE=ON.")

        merged = profile_dir / "coverage.profdata"
        subprocess.run([*profdata_tool, "merge", "-sparse", "-o", str(merged),
                        *map(str, profiles)], check=True)
        export = subprocess.check_output([*cov_tool, "export", f"-instr-profile={merged}",
                                          str(test_binary), f"-object={app_binary}"], text=True)

    coverage = json.loads(export)["data"][0]
    write_coverage_xml(coverage, project_dir, report_dir / "coverage.xml")
    print(f"Отчёты сохранены в {report_dir}")


def main():
    parser = argparse.ArgumentParser(description="Сформировать XML-отчёты CTest и LLVM.")
    parser.add_argument("build_dir", type=Path, help="Папка сборки с ENABLE_COVERAGE=ON")
    args = parser.parse_args()
    project_dir = Path(__file__).resolve().parents[1]
    try:
        run_reports(args.build_dir.resolve(), project_dir)
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Не удалось сформировать отчёты. {error}\n")


if __name__ == "__main__":
    main()
