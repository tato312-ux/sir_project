from flask import Flask, render_template, request
import subprocess
import os

app = Flask(__name__)

@app.route("/", methods=["GET", "POST"])
def index():
    data = None

    if request.method == "POST":
        N = request.form.get("N")
        steps = request.form.get("steps")
        beta = request.form.get("beta")
        gamma = request.form.get("gamma")
        threads = request.form.get("threads")

        # Ruta donde está el ejecutable C
        exe_path = os.path.join(os.getcwd(), "sir_omp")

        # Ejecutar el programa C
        result = subprocess.run(
            [exe_path, N, steps, beta, gamma, threads],
            capture_output=True,
            text=True
        )

        raw_output = result.stdout.strip().split("\n")

        # Convertir salida en números
        data = []
        for line in raw_output:
            S, I, R = line.split()
            data.append({
                "S": int(S),
                "I": int(I),
                "R": int(R)
            })

    return render_template("index.html", data=data)
    
if __name__ == "__main__":
    app.run(debug=True)











