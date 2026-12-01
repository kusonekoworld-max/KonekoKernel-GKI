#!/usr/bin/env python3

import pathlib
import re
import sys

import yaml

WORKFLOW_DIR = pathlib.Path(".github/workflows")
ACTION_DIR = pathlib.Path(".github/actions")


def find_action_files():
    if not ACTION_DIR.exists():
        return []
    return sorted(
        p
        for p in ACTION_DIR.rglob("action.yml")
    ) + sorted(
        p
        for p in ACTION_DIR.rglob("action.yaml")
    )


def find_workflow_files():
    if not WORKFLOW_DIR.exists():
        return []
    return sorted(
        list(WORKFLOW_DIR.glob("*.yml")) + list(WORKFLOW_DIR.glob("*.yaml"))
    )


def check_jobs(data):
    errors = []
    jobs = data.get("jobs")

    if jobs is None:
        errors.append("missing top-level 'jobs' key")
        return errors

    if not isinstance(jobs, dict) or not jobs:
        errors.append("'jobs' must be a non-empty mapping")
        return errors

    for job_name, job in jobs.items():
        if not isinstance(job, dict):
            errors.append(f"job '{job_name}': must be a mapping")
            continue

        if "runs-on" not in job and "uses" not in job:
            errors.append(f"job '{job_name}': missing 'runs-on' (or 'uses' for reusable workflows)")

        steps = job.get("steps")
        if steps is None:
            if "uses" not in job:
                errors.append(f"job '{job_name}': missing 'steps'")
            continue

        if not isinstance(steps, list):
            errors.append(f"job '{job_name}': 'steps' must be a list")
            continue

        for index, step in enumerate(steps, start=1):
            if not isinstance(step, dict):
                errors.append(f"job '{job_name}', step {index}: must be a mapping")
                continue
            if "run" not in step and "uses" not in step:
                name = step.get("name", f"step {index}")
                errors.append(f"job '{job_name}', '{name}': missing 'run' or 'uses'")

    return errors


def check_file(path):
    errors = []
    try:
        with path.open(encoding="utf-8") as handle:
            data = yaml.safe_load(handle)
    except yaml.YAMLError as error:
        mark = getattr(error, "problem_mark", None)
        if mark is not None:
            errors.append(f"YAML error at line {mark.line + 1}, column {mark.column + 1}: {error}")
        else:
            errors.append(f"YAML error: {error}")
        return errors

    if not isinstance(data, dict):
        errors.append("file does not parse to a mapping at the top level")
        return errors

    # PyYAML parses the unquoted key 'on' as boolean True in YAML 1.1.
    if "on" not in data and True not in data:
        errors.append("missing top-level 'on' trigger key")

    errors.extend(check_jobs(data))
    return errors


def check_action(path):
    """Validate a composite action.

    Composite run steps must declare 'shell'. Without it the template fails to
    load at runtime, not at parse time, so the job dies on the first step with
    "Required property is missing: shell" and nothing runs. Run 36917322002 hit
    exactly this.
    """
    errors = []
    try:
        with path.open(encoding="utf-8") as handle:
            data = yaml.safe_load(handle)
    except yaml.YAMLError as error:
        errors.append(f"YAML error: {error}")
        return errors

    if not isinstance(data, dict):
        errors.append("file does not parse to a mapping at the top level")
        return errors

    runs = data.get("runs")
    if runs is None:
        errors.append("missing top-level 'runs' key")
        return errors

    using = runs.get("using") if isinstance(runs, dict) else None
    if using != "composite":
        return errors

    steps = runs.get("steps")
    if not isinstance(steps, list):
        errors.append("composite 'runs.steps' must be a list")
        return errors

    for index, step in enumerate(steps, start=1):
        if not isinstance(step, dict):
            errors.append(f"step {index}: must be a mapping")
            continue
        name = step.get("name", f"step {index}")
        if "run" not in step and "uses" not in step:
            errors.append(f"'{name}': missing 'run' or 'uses'")
            continue
        if "run" in step and "shell" not in step:
            errors.append(
                f"'{name}': composite 'run' step is missing 'shell' "
                f"(template fails to load at runtime without it)"
            )

    errors.extend(check_declared_inputs(path, data, steps))
    return errors


INPUT_REF = re.compile(r"inputs\.([A-Za-z_][A-Za-z0-9_-]*)")


def check_declared_inputs(path, data, steps):
    """Every inputs.X a step reads must exist in the action's `inputs:` block.

    Composite actions receive nothing from the caller's `with:` unless the
    input is declared. When it is not, inputs.X resolves to an empty string and
    the action silently runs with no configuration. release-from-run shipped
    like that: it read inputs.source_run_id and inputs.release_type with no
    `inputs:` block at all, so the run-id validation always failed.
    """
    errors = []
    declared = data.get("inputs")
    declared = set(declared) if isinstance(declared, dict) else set()

    referenced = set()
    for step in steps:
        if not isinstance(step, dict):
            continue
        for key in ("run", "with", "env", "if"):
            value = step.get(key)
            if isinstance(value, dict):
                value = "\n".join(str(v) for v in value.values())
            if isinstance(value, str):
                referenced.update(INPUT_REF.findall(value))
        with_block = step.get("with")
        if isinstance(with_block, dict):
            for item in with_block.values():
                if isinstance(item, str):
                    referenced.update(INPUT_REF.findall(item))

    for name in sorted(referenced - declared):
        errors.append(
            f"reads inputs.{name} but never declares it in 'inputs:' "
            f"(composite actions receive nothing from the caller otherwise)"
        )

    # Unused declarations are only a warning: most of them are deliberate
    # forward-compatibility (callers pass version/kernel_version uniformly) and
    # failing on them would make this check too noisy to be useful.
    return errors


def main():
    status = 0

    files = find_workflow_files()
    if not files:
        print(f"No workflow files found in {WORKFLOW_DIR}.")
    else:
        for path in files:
            errors = check_file(path)
            if errors:
                status = 1
                print(f"Issues in: {path}")
                for error in errors:
                    print(f"  {error}")
        print(f"Checked {len(files)} workflow file(s).")

    actions = find_action_files()
    for path in actions:
        errors = check_action(path)
        if errors:
            status = 1
            print(f"Issues in: {path}")
            for error in errors:
                print(f"  {error}")
    if actions:
        print(f"Checked {len(actions)} composite action(s).")

    return status


if __name__ == "__main__":
    sys.exit(main())
