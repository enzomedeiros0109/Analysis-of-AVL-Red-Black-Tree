from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, MultipleLocator
import numpy as np

from graphics import GRAPHICS_DIRECTORY, GRID_COLOR, TEXT_SECONDARY, TREES, finish_figure, \
    read_structure_table, read_time_table, style_axis
from table import EXPECTED_REPETITIONS, SCENARIOS, TABLES_DIRECTORY, format_input


REGRESSION_DIRECTORY = GRAPHICS_DIRECTORY / "regressao"
THEORETICAL_HEIGHT = {"avl": 1.44, "red-black": 2.0}


def linear_fit(x, y):
    slope, intercept = np.polyfit(x, y, 1)
    predicted = slope * x + intercept
    r_squared = 1 - np.sum((y - predicted) ** 2) / np.sum((y - np.mean(y)) ** 2)
    return slope, intercept, r_squared


def scientific(value):
    mantissa, exponent = f"{value:.3e}".split("e")
    return rf"{mantissa}\times10^{{{int(exponent)}}}"


def plot_build_regression(scenario, scenario_name, tables_directory, output_directory):
    figure, axis = plt.subplots(figsize=(12, 6.5))
    largest = 0

    for tree, (tree_name, color, marker, line_width, marker_size, layer) in TREES.items():
        table = read_time_table(tables_directory / tree / scenario / "tabela_construcao.csv")
        n = table.index.to_numpy(dtype=float)
        means = table["Média (ms)"].to_numpy(dtype=float)
        n_log_n = n * np.log2(n)
        c, d, r_squared = linear_fit(n_log_n, means)
        k = means[0] / n_log_n[0]
        largest = max(largest, n.max())

        curve = np.linspace(n.min(), n.max(), 400)
        curve_log = curve * np.log2(curve)
        axis.plot(
            curve, c * curve_log + d, color=color, linewidth=line_width * 0.8, zorder=layer,
            label=rf"{tree_name} — regressão $c\,n\log_2 n + d$   "
                  rf"($c = {scientific(c)}$, $d = {d:.3g}$ ms, $R^2 = {r_squared:.4f}$)",
        )
        axis.plot(
            curve, k * curve_log, color=color, linewidth=1.6, linestyle="--", zorder=layer - 1,
            label=rf"{tree_name} — forma teórica $k\,n\log_2 n$ (ancorada em n = 1.000)",
        )
        axis.errorbar(
            n, means,
            yerr=[means - table["inferior"].to_numpy(), table["superior"].to_numpy() - means],
            fmt=marker, color=color, markersize=marker_size + 1.5,
            markeredgecolor="white", markeredgewidth=1,
            ecolor=color, elinewidth=1.2, capsize=4, capthick=1.2,
            label=f"{tree_name} — tempo médio medido (IC 95%)", zorder=layer + 2,
        )
        print(f"{tree_name} — {scenario_name}: c = {c:.4g} ms, d = {d:.4g} ms, R² = {r_squared:.4f}")

    axis.set_xlim(0, largest * 1.04)
    axis.set_ylim(bottom=0)
    axis.xaxis.set_major_locator(MultipleLocator(100000))
    axis.xaxis.set_major_formatter(FuncFormatter(lambda value, _: format_input(value)))
    axis.set_xlabel("Tamanho da entrada (n) — escala linear", fontsize=11, color=TEXT_SECONDARY)
    axis.set_ylabel("Tempo médio de construção (ms) — escala linear", fontsize=11, color=TEXT_SECONDARY)
    axis.grid(axis="y", color=GRID_COLOR, linewidth=0.8, linestyle="-")
    axis.set_axisbelow(True)
    axis.spines[["top", "right"]].set_visible(False)
    axis.spines[["left", "bottom"]].set_color("#bdbdbd")
    axis.tick_params(axis="both", labelsize=9.5, colors=TEXT_SECONDARY)

    finish_figure(
        figure, axis,
        f"Regressão do tempo de construção — {scenario_name}",
        f"AVL × Rubro-Negra · mínimos quadrados sobre as médias de {EXPECTED_REPETITIONS} repetições",
        output_directory / f"graph_avl_rb_regressao_construcao_{scenario}.png",
    )


def plot_height_regression(scenario, scenario_name, tables_directory, output_directory):
    figure, axis = plt.subplots(figsize=(12, 6.5))
    inputs = None
    top = 0

    for tree, (tree_name, color, marker, line_width, marker_size, layer) in TREES.items():
        table = read_structure_table(tables_directory / tree / scenario / "tabela_altura_rotacoes.csv")
        inputs = list(table.index)
        n = table.index.to_numpy(dtype=float)
        heights = table["Altura média"].to_numpy(dtype=float)
        a, b, r_squared = linear_fit(np.log2(n), heights)
        theoretical = THEORETICAL_HEIGHT[tree]

        curve = np.geomspace(n.min(), n.max(), 200)
        theoretical_curve = theoretical * np.log2(curve)
        top = max(top, theoretical_curve.max(), heights.max())

        axis.plot(
            curve, a * np.log2(curve) + b, color=color, linewidth=line_width * 0.8, zorder=layer,
            label=rf"{tree_name} — regressão $a\,\log_2 n + b$   "
                  rf"($a = {a:.3f}$, $b = {b:.3f}$, $R^2 = {r_squared:.4f}$)",
        )
        axis.plot(
            curve, theoretical_curve, color=color, linewidth=1.6, linestyle="--", zorder=layer - 1,
            label=rf"{tree_name} — limite teórico ${theoretical:g}\,\log_2 n$",
        )
        axis.plot(
            n, heights, linestyle="none", marker=marker, color=color, markersize=marker_size + 1.5,
            markeredgecolor="white", markeredgewidth=1, zorder=layer + 2,
            label=f"{tree_name} — altura média medida",
        )
        print(f"{tree_name} — {scenario_name}: a = {a:.4f} (teórico {theoretical:g}, "
              f"a / a teórico = {a / theoretical:.3f}), b = {b:.4f}, R² = {r_squared:.4f}")

    style_axis(axis, inputs, "Altura média")
    axis.set_xlim(min(inputs) / 1.25, max(inputs) * 1.25)
    axis.set_ylim(0, top * 1.45)

    finish_figure(
        figure, axis,
        f"Regressão da altura — {scenario_name}",
        f"AVL × Rubro-Negra · ajuste a·log₂(n) + b sobre a altura média de {EXPECTED_REPETITIONS} repetições",
        output_directory / f"graph_avl_rb_regressao_altura_{scenario}.png",
    )


def generate_graphics(tables_directory=TABLES_DIRECTORY, output_directory=REGRESSION_DIRECTORY):
    tables_directory = Path(tables_directory)
    output_directory = Path(output_directory)

    for scenario, scenario_name in SCENARIOS.items():
        plot_build_regression(scenario, scenario_name, tables_directory, output_directory)
        plot_height_regression(scenario, scenario_name, tables_directory, output_directory)

    print(f"\nGráficos salvos em: {output_directory}")


if __name__ == "__main__":
    generate_graphics()
