import path as p


def main():
    x: str = p.join("x", "y")
    print(p.basename(x))
