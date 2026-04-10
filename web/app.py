from pathlib import Path
import shutil
import subprocess

from flask import Flask, render_template, request

app = Flask(__name__)

BASE_DIR = Path(__file__).resolve().parent
PROJECT_DIR = BASE_DIR.parent


def find_simulator_executable():
    candidates = [
        PROJECT_DIR / "sir_omp.exe",
        PROJECT_DIR / "sir_omp",
        BASE_DIR / "sir_omp.exe",
        BASE_DIR / "sir_omp",
    ]

    for candidate in candidates:
        if candidate.exists() and candidate.is_file():
            return candidate

    return None


def parse_form_values(form):
    values = {
        "N": int(form.get("N", 50)),
        "steps": int(form.get("steps", 200)),
        "threads": int(form.get("threads", 4)),
        "beta": float(form.get("beta", 0.3)),
        "gamma": float(form.get("gamma", 0.1)),
    }

    if values["N"] <= 0 or values["steps"] <= 0 or values["threads"] <= 0:
        raise ValueError("N, steps y threads deben ser mayores que cero.")

    if not 0 <= values["beta"] <= 1 or not 0 <= values["gamma"] <= 1:
        raise ValueError("beta y gamma deben estar en el rango [0, 1].")

    return values


def build_summary(data):
    peak = max(data, key=lambda row: row["I"])
    final = data[-1]

    return {
        "peak_infected": peak["I"],
        "peak_step": peak["step"],
        "final_susceptible": final["S"],
        "final_infected": final["I"],
        "final_recovered": final["R"],
    }


@app.route("/", methods=["GET", "POST"])
def index():
    defaults = {"N": 50, "steps": 200, "beta": 0.3, "gamma": 0.1, "threads": 4}
    data = None
    error = None
    summary = None
    form_values = defaults.copy()

    if request.method == "POST":
        try:
            form_values = parse_form_values(request.form)
            executable = find_simulator_executable()
            if executable is None:
                raise FileNotFoundError(
                    "No se encontro el ejecutable del simulador. Compila src/sir_omp.c y "
                    "genera sir_omp o sir_omp.exe en la raiz del proyecto o en la carpeta web."
                )

            command = [
                str(executable),
                str(form_values["N"]),
                str(form_values["steps"]),
                str(form_values["beta"]),
                str(form_values["gamma"]),
                str(form_values["threads"]),
            ]

            result = subprocess.run(
                command,
                capture_output=True,
                text=True,
                check=False,
                cwd=str(PROJECT_DIR),
            )

            if result.returncode != 0:
                stderr = result.stderr.strip() or "El simulador termino con error."
                raise RuntimeError(stderr)

            lines = [line.strip() for line in result.stdout.splitlines() if line.strip()]
            if not lines:
                raise RuntimeError("El simulador no devolvio datos.")

            data = []
            for step_index, line in enumerate(lines, start=1):
                try:
                    s_value, i_value, r_value = map(int, line.split())
                except ValueError as exc:
                    raise RuntimeError(
                        f"Salida invalida del simulador en la linea {step_index}: {line}"
                    ) from exc

                data.append(
                    {
                        "step": step_index,
                        "S": s_value,
                        "I": i_value,
                        "R": r_value,
                    }
                )

            summary = build_summary(data)

        except ValueError as exc:
            error = str(exc)
        except OSError as exc:
            hint = ""
            if shutil.which("gcc") is None and shutil.which("clang") is None:
                hint = " Ademas, en este entorno no se detecto gcc ni clang."
            error = f"No se pudo ejecutar el simulador: {exc}.{hint}"
        except RuntimeError as exc:
            error = str(exc)
        except FileNotFoundError as exc:
            error = str(exc)

    return render_template(
        "index.html",
        data=data,
        error=error,
        summary=summary,
        form_values=form_values,
    )


if __name__ == "__main__":
    app.run(debug=True)
