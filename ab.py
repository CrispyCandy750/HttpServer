import subprocess
import re
import argparse
import sys


def run_ab(n, c, url):
    """
    执行一次 ab 命令，并返回解析出的 Time per request 数值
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

    # 匹配: Time per request:       3.756 [ms] (mean, across all concurrent requests)
    match = re.search(
        r"Time per request:\s+([\d.]+)\s+\[ms\]\s+\(mean, across all concurrent requests\)",
        output
    )

    if not match:
        print("未找到 Time per request 行")
        sys.exit(1)

    return float(match.group(1))


def main():
    parser = argparse.ArgumentParser(description="Run ab multiple times and compute average Time per request.")
    parser.add_argument("-n", type=int, required=True, help="Number of requests")
    parser.add_argument("-c", type=int, required=True, help="Concurrency level")
    parser.add_argument("-m", type=int, required=True, help="Number of repetitions")
    parser.add_argument("--url", type=str, required=True, help="Target URL")

    args = parser.parse_args()

    n = args.n
    c = args.c
    m = args.m
    url = args.url

    times = []

    for i in range(m):
        print(f"第 {i+1} 次执行...")
        t = run_ab(n, c, url)
        print(f"Time per request: {t} ms")
        times.append(t)

    avg_time = sum(times) / len(times)

    print("\n==============================")
    print(f"执行次数: {m}")
    print(f"平均 Time per request: {avg_time:.3f} ms")
    print("==============================")


if __name__ == "__main__":
    main()
