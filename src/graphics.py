from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FixedLocator, NullLocator
import pandas as pd

from table import CI_TITLE, EXPECTED_REPETITIONS, SCENARIOS, STRUCTURE_HEADERS, STRUCTURE_METRICS, \
    TABLES_DIRECTORY, TIME_METRICS, format_input


GRAPHICS_DIRECTORY = TABLES_DIRECTORY.parent / "graphics"
TREES = {
    "avl": ("AVL", "#257de0", "o", 1.8, 5.5, 4),
    "red-black": ("Rubro-Negra", "#f47230", "s", 3.6, 8, 3),
}
TEXT_PRIMARY = "#191919"
TEXT_SECONDARY = "#666666"
GRID_COLOR = "#e3e3e3"
LOG_SCALE_METRICS = {"rotacoes", "rotacoes_remocao"}


def read_time_table(path):
    table = pd.read_csv(path, header=[0, 1])
    table.columns = [
        subtitle if title == CI_TITLE else title
        for title, subtitle in table.columns
    ]
    table = table.set_index("Entrada").sort_index()

    for n, row in table.iterrows():
        if not row["inferior"] <= row["Média (ms)"] <= row["superior"]:
            raise ValueError(f"IC de 95% inconsistente em {path}, entrada {n}.")

    return table


def read_structure_table(path):
    table = pd.read_csv(path)
    if list(table.columns) != STRUCTURE_HEADERS:
        raise ValueError(f"Colunas inesperadas em {path}.")
    return table.set_index("Entrada").sort_index()


def style_axis(axis, inputs, y_label):
    axis.set_xscale("log")
    axis.xaxis.set_major_locator(FixedLocator(inputs))
    axis.xaxis.set_minor_locator(NullLocator())
    axis.set_xticklabels([format_input(n) for n in inputs], rotation=0)
    axis.set_xlim(min(inputs) / 1.25, max(inputs) * 2.4)
    axis.set_xlabel("Tamanho da entrada (n) — escala logarítmica", fontsize=11, color=TEXT_SECONDARY)
    axis.set_ylabel(y_label, fontsize=11, color=TEXT_SECONDARY)
    axis.grid(axis="y", which="major", color=GRID_COLOR, linewidth=0.8, linestyle="-")
    axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    axis.spines[["left", "bottom"]].set_color("#bdbdbd")
    axis.tick_params(axis="both", labelsize=9.5, colors=TEXT_SECONDARY)


def label_line_ends(axis, ends):
    figure = axis.figure
    figure.canvas.draw()
    positions = []
    for name, x, y in ends:
        points = axis.transData.transform((x, y))[1] * 72 / figure.dpi
        positions.append([name, x, y, points])

    positions.sort(key=lambda item: item[3])
    offsets = [0.0] * len(positions)
    minimum_gap = 15
    for index in range(1, len(positions)):
        gap = (positions[index][3] + offsets[index]) - (positions[index - 1][3] + offsets[index - 1])
        if gap < minimum_gap:
            shift = (minimum_gap - gap) / 2
            offsets[index - 1] -= shift
            offsets[index] += shift

    for (name, x, y, _), offset in zip(positions, offsets):
        axis.annotate(
            name, xy=(x, y), xytext=(10, offset), textcoords="offset points",
            ha="left", va="center", fontsize=11, color=TEXT_PRIMARY, fontweight="bold",
        )


def finish_figure(figure, axis, title, subtitle, path):
    axis.set_title(subtitle, fontsize=11, color=TEXT_SECONDARY, loc="left", pad=12)
    axis.legend(loc="upper left", frameon=False, fontsize=10.5, labelcolor=TEXT_PRIMARY)
    figure.tight_layout(rect=(0, 0, 1, 0.93))
    figure.text(axis.get_position().x0, 0.965, title, fontsize=17, color=TEXT_PRIMARY,
                ha="left", va="center", fontweight="bold")
    path.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(path, dpi=180, facecolor="white")
    plt.close(figure)


def plot_time_metric(scenario, scenario_name, metric, metric_name, tables_directory, graphics_directory):
    figure, axis = plt.subplots(figsize=(12, 6.5))
    ends = []
    inputs = None

    for tree_folder, (tree_name, color, marker, line_width, marker_size, layer) in TREES.items():
        table = read_time_table(tables_directory / tree_folder / scenario / f"tabela_{metric}.csv")
        inputs = list(table.index)
        means = table["Média (ms)"]

        axis.errorbar(
            table.index, means,
            yerr=[means - table["inferior"], table["superior"] - means],
            color=color, marker=marker, markersize=marker_size, linewidth=line_width,
            markeredgecolor="white", markeredgewidth=1,
            ecolor=color, elinewidth=1.2, capsize=4, capthick=1.2,
            label=tree_name, zorder=layer,
        )
        ends.append((tree_name, table.index[-1], means.iloc[-1]))

    axis.set_yscale("log")
    style_axis(axis, inputs, "Tempo médio (ms) — escala logarítmica")
    label_line_ends(axis, ends)
    finish_figure(
        figure, axis,
        f"{metric_name} — {scenario_name}",
        f"AVL × Rubro-Negra · média de {EXPECTED_REPETITIONS} repetições · "
        "barras de erro: intervalo de confiança de 95%",
        graphics_directory / scenario / f"graph_avl_rb_{metric}_{scenario}.png",
    )


def plot_structure_metric(scenario, scenario_name, metric, metric_name, tables_directory, graphics_directory):
    figure, axis = plt.subplots(figsize=(12, 6.5))
    ends = []
    inputs = None

    for tree_folder, (tree_name, color, marker, line_width, marker_size, layer) in TREES.items():
        table = read_structure_table(tables_directory / tree_folder / scenario / "tabela_altura_rotacoes.csv")
        inputs = list(table.index)
        values = table[metric_name]

        axis.plot(
            table.index, values,
            color=color, marker=marker, markersize=marker_size, linewidth=line_width,
            markeredgecolor="white", markeredgewidth=1,
            label=tree_name, zorder=layer,
        )
        ends.append((tree_name, table.index[-1], values.iloc[-1]))

    if metric in LOG_SCALE_METRICS:
        axis.set_yscale("log")
        y_label = f"{metric_name} — escala logarítmica"
    else:
        axis.set_ylim(bottom=0)
        y_label = metric_name

    style_axis(axis, inputs, y_label)
    label_line_ends(axis, ends)
    finish_figure(
        figure, axis,
        f"{metric_name} — {scenario_name}",
        f"AVL × Rubro-Negra · média de {EXPECTED_REPETITIONS} repetições",
        graphics_directory / scenario / f"graph_avl_rb_{metric}_{scenario}.png",
    )


def generate_graphics(tables_directory=TABLES_DIRECTORY, graphics_directory=GRAPHICS_DIRECTORY):
    tables_directory = Path(tables_directory)
    graphics_directory = Path(graphics_directory)

    for scenario, scenario_name in SCENARIOS.items():
        for metric, (_, metric_name) in TIME_METRICS.items():
            plot_time_metric(scenario, scenario_name, metric, metric_name, tables_directory, graphics_directory)
        for metric, (_, metric_name) in STRUCTURE_METRICS.items():
            plot_structure_metric(scenario, scenario_name, metric, metric_name, tables_directory, graphics_directory)
        print(f"{scenario_name}: {graphics_directory / scenario}")


if __name__ == "__main__":
    generate_graphics()
