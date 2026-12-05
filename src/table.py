from pathlib import Path
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle
import numpy as np
import pandas as pd
from scipy.stats import t


ROOT = Path(__file__).resolve().parent.parent
DATA_DIRECTORY = ROOT / "data"
TABLES_DIRECTORY = DATA_DIRECTORY / "tables"
EXPECTED_REPETITIONS = 50

TREES = {
    "avl": ("avl", "Árvore AVL"),
    "red-black": ("rb", "Árvore Rubro-Negra"),
}
SCENARIOS = {
    "crescente": "Inserção crescente",
    "decrescente": "Inserção decrescente",
    "aleatorio": "Inserção aleatória",
}
TIME_METRICS = {
    "construcao": ("tempo_construcao_s", "Tempo de construção"),
    "busca": ("tempo_busca_s", "Tempo de busca"),
    "remocao": ("tempo_remocao_s", "Tempo de remoção"),
}
STRUCTURE_METRICS = {
    "altura": ("altura", "Altura média"),
    "rotacoes": ("rotacoes", "Rotações médias (construção)"),
    "rotacoes_remocao": ("rotacoes_remocao", "Rotações médias (remoção)"),
}
RAW_COLUMNS = ["n", "repeticao"] + [column for column, _ in TIME_METRICS.values()] + [
    column for column, _ in STRUCTURE_METRICS.values()
]

CI_TITLE = "Intervalo de Confiança 95% (ms)"
TIME_HEADERS = [
    ("Entrada", ""), ("Média (ms)", ""), ("Desvio padrão (ms)", ""),
    (CI_TITLE, "inferior"), (CI_TITLE, "superior"),
    ("Mínimo (ms)", ""), ("Máximo (ms)", ""),
]
STRUCTURE_HEADERS = ["Entrada"] + [name for _, name in STRUCTURE_METRICS.values()]

HEADER_COLOR = "#183b59"
BORDER_COLOR = "#d3dce5"
TEXT_COLOR = "#172638"
ROW_COLORS = ("#ffffff", "#f4f7fa")


def read_measurements(path):
    data = pd.read_csv(path)

    missing = [column for column in RAW_COLUMNS if column not in data.columns]
    if missing:
        raise ValueError(f"{path}: colunas ausentes: {', '.join(missing)}")

    values = data[RAW_COLUMNS]
    if values.isna().any().any() or not np.isfinite(values.to_numpy(dtype=float)).all():
        raise ValueError(f"{path}: valor ausente ou inválido em uma medição.")
    if (values < 0).any().any():
        raise ValueError(f"{path}: valor negativo em uma medição.")

    counts = data.groupby("n").size()
    incomplete = counts[counts.ne(EXPECTED_REPETITIONS)]
    if not incomplete.empty:
        print(
            f"Aviso: {path.name} tem entradas com quantidade diferente de "
            f"{EXPECTED_REPETITIONS} repetições:\n{incomplete.to_string()}",
            file=sys.stderr,
        )

    return data


def time_statistics(data, column):
    milliseconds = data.assign(valor=data[column] * 1000)
    table = milliseconds.groupby("n", sort=True)["valor"].agg(
        count="count", mean="mean", std="std", min="min", max="max",
    ).reset_index()

    margin = t.ppf(0.975, table["count"] - 1) * table["std"] / np.sqrt(table["count"])
    table["lower"] = table["mean"] - margin
    table["upper"] = table["mean"] + margin
    return table[["n", "mean", "std", "lower", "upper", "min", "max"]]


def structure_statistics(data):
    columns = [column for column, _ in STRUCTURE_METRICS.values()]
    return data.groupby("n", sort=True)[columns].mean().reset_index()


def format_input(value):
    return f"{int(value):,}".replace(",", ".")


def format_time(value):
    return "—" if pd.isna(value) else f"{value:.4g}"


def format_mean(value):
    return str(int(value)) if float(value).is_integer() else f"{value:.2f}"


def draw_table(path, title, subtitle, widths, header_cells, rows):
    row_height = 1 / (len(rows) + 2)
    figure_height = max(4.8, 1.6 + 0.45 * (len(rows) + 2))
    figure, axis = plt.subplots(figsize=(16 * sum(widths), figure_height))
    figure.subplots_adjust(left=0.03, right=0.97, bottom=0.04, top=0.84)
    axis.axis("off")
    figure.text(0.5, 0.95, title, ha="center", va="center",
                fontsize=19, fontweight="bold", color="#18334f")
    figure.text(0.5, 0.895, subtitle, ha="center", va="center",
                fontsize=11.5, color="#666666")

    total_width = sum(widths)
    positions = [0]
    for width in widths:
        positions.append(positions[-1] + width / total_width)

    def draw_cell(first_column, span, y, height, text, color, header=False):
        x = positions[first_column]
        width = positions[first_column + span] - x
        axis.add_patch(Rectangle(
            (x, y), width, height,
            facecolor=color, edgecolor=BORDER_COLOR, linewidth=0.7,
            transform=axis.transAxes, clip_on=False,
        ))
        axis.text(
            x + width / 2, y + height / 2, text,
            ha="center", va="center", fontsize=11.5,
            color="white" if header else TEXT_COLOR,
            fontweight="bold" if header else "normal",
            transform=axis.transAxes,
        )

    for first_column, span, first_row, row_span, text in header_cells:
        y = 1 - (first_row + row_span) * row_height
        draw_cell(first_column, span, y, row_span * row_height, text, HEADER_COLOR, header=True)

    for index, row in enumerate(rows):
        color = ROW_COLORS[index % 2]
        for column, text in enumerate(row):
            draw_cell(column, 1, 1 - (index + 3) * row_height, row_height, text, color)

    figure.savefig(path, dpi=180, facecolor="white")
    plt.close(figure)


def save_time_table(table, folder, tree_prefix, tree_name, metric, metric_name, scenario, scenario_name):
    output = table.copy()
    output.columns = pd.MultiIndex.from_tuples(TIME_HEADERS)
    output.to_csv(folder / f"tabela_{metric}.csv", index=False, float_format="%.10g")

    rows = [
        [format_input(row["n"])] + [format_time(row[column]) for column in table.columns[1:]]
        for _, row in table.iterrows()
    ]
    header_cells = [
        (0, 1, 0, 2, TIME_HEADERS[0][0]),
        (1, 1, 0, 2, TIME_HEADERS[1][0]),
        (2, 1, 0, 2, TIME_HEADERS[2][0]),
        (3, 2, 0, 1, CI_TITLE),
        (3, 1, 1, 1, TIME_HEADERS[3][1]),
        (4, 1, 1, 1, TIME_HEADERS[4][1]),
        (5, 1, 0, 2, TIME_HEADERS[5][0]),
        (6, 1, 0, 2, TIME_HEADERS[6][0]),
    ]
    draw_table(
        folder / f"table_{tree_prefix}_{metric}_{scenario}.png",
        f"{tree_name} — {metric_name} — {scenario_name}",
        f"{EXPECTED_REPETITIONS} repetições por entrada · tempos em milissegundos",
        [0.10, 0.14, 0.16, 0.15, 0.15, 0.15, 0.15],
        header_cells,
        rows,
    )


def save_structure_table(table, folder, tree_prefix, tree_name, scenario, scenario_name):
    output = table.copy()
    output.columns = STRUCTURE_HEADERS
    output.to_csv(folder / "tabela_altura_rotacoes.csv", index=False, float_format="%.10g")

    rows = [
        [format_input(row["n"])] + [format_mean(row[column]) for column in table.columns[1:]]
        for _, row in table.iterrows()
    ]
    header_cells = [
        (column, 1, 0, 2, header.replace(" (", "\n("))
        for column, header in enumerate(STRUCTURE_HEADERS)
    ]
    draw_table(
        folder / f"table_{tree_prefix}_altura_rotacoes_{scenario}.png",
        f"{tree_name} — Altura e rotações — {scenario_name}",
        f"Médias de {EXPECTED_REPETITIONS} repetições por entrada",
        [0.13, 0.15, 0.20, 0.20],
        header_cells,
        rows,
    )


def generate_tables(data_directory=DATA_DIRECTORY, tables_directory=TABLES_DIRECTORY):
    data_directory = Path(data_directory)
    tables_directory = Path(tables_directory)

    for tree_folder, (tree_prefix, tree_name) in TREES.items():
        for scenario, scenario_name in SCENARIOS.items():
            path = data_directory / tree_folder / f"{tree_prefix}_{scenario}.csv"
            if not path.is_file():
                print(f"Aviso: arquivo ausente: {path}", file=sys.stderr)
                continue

            data = read_measurements(path)
            folder = tables_directory / tree_folder / scenario
            folder.mkdir(parents=True, exist_ok=True)

            for metric, (column, metric_name) in TIME_METRICS.items():
                table = time_statistics(data, column)
                save_time_table(table, folder, tree_prefix, tree_name,
                                metric, metric_name, scenario, scenario_name)

            save_structure_table(structure_statistics(data), folder,
                                 tree_prefix, tree_name, scenario, scenario_name)
            print(f"{tree_name} — {scenario_name}: {folder}")

    print(f"\nTabelas salvas em: {tables_directory}")


if __name__ == "__main__":
    generate_tables()
