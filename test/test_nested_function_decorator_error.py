def outer(x: int) -> int:
    @staticmethod
    def helper(v: int) -> int:
        return v

    return helper(x)


def main():
    print(outer(1))
