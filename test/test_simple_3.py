class Simple:
    value: int

    def __init__(self, val):
        self.value = val


def main():
    s = Simple(42)
    print(s.value)
