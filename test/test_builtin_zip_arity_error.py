def main():
    xs: list[int] = [1]
    ys: list[int] = [2]
    zs: list[int] = [3]
    for a, b in zip(xs, ys, zs):
        print(a)
        print(b)
