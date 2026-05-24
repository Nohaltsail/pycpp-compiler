def main():
    xs: list[int] = [1, 2]
    text: str = "ab"
    for a, b in zip(xs, text):
        print(a)
        print(b)
