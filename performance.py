import subprocess
import re
import argparse
import sys


C_VALUES = [1, 10, 20, 30, 40, 50]
N_VALUES = [100, 200, 300, 400, 500, 600]


def run_ab(n, c, url):
    """
    执行一次 ab 并返回 Time per request 数值
    """
    cmd = ["ab", "-n", str(n), "-c", str(c), url]

    try:
        result = subprocess.run(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            check=True
        )
    except subprocess.CalledProcessError as e:
        print("ab 执行失败：")
        print(e.stderr)
        sys.exit(1)

    output = result.stdout

    match = re.search(
        r"Time per request:\s+([\d.]+)\s+\[ms\]\s+\(mean, across all concurrent requests\)",
        output
    )

    if not match:
        print("未找到 Time per request 行")
        sys.exit(1)

    return float(match.group(1))


def run_and_average(n, c, m, url):
    """
    对同一组 (n, c) 执行 m 次，返回平均值
    """
    times = []
    for _ in range(m):
        t = run_ab(n, c, url)
        times.append(t)

    return sum(times) / len(times)


def generate_markdown_table(results):
    """
    生成 Markdown 表格
    """
    header = "| c↓n→ | " + " | ".join(str(n) for n in N_VALUES) + " |"
    separator = "| ---- | " + " | ".join(["----"] * len(N_VALUES)) + " |"

    print(header)
    print(separator)

    for c in C_VALUES:
        row = [f"{results[c][n]:.3f}" for n in N_VALUES]
        print(f"| {c} | " + " | ".join(row) + " |")


def main():
    parser = argparse.ArgumentParser(description="Generate ab benchmark markdown table.")
    parser.add_argument("-m", type=int, required=True, help="Number of repetitions per test")
    parser.add_argument("--url", type=str, required=True, help="Target URL")

    args = parser.parse_args()
    m = args.m
    url = args.url

    results = {}

    for c in C_VALUES:
        results[c] = {}
        for n in N_VALUES:
            print(f"正在测试 c={c}, n={n} ...")
            avg = run_and_average(n, c, m, url)
            print(f"平均值: {avg:.3f} ms\n")
            results[c][n] = avg

    print("\n\n===== Markdown 结果表 =====\n")
    generate_markdown_table(results)


if __name__ == "__main__":
    main()
