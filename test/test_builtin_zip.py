def main():
    xs: list[int] = [1, 2, 3]
    ys: list[int] = [10, 20]
    for a, b in zip(xs, ys):
        print(a)
        print(b)
