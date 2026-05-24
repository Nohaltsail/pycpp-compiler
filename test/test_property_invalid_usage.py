class Bad:
    @property
    def value(self, x: int) -> int:
        return x


def main():
    b = Bad()
    print(b.value)
