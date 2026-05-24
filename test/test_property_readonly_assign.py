class ReadOnly:
    def __init__(self):
        pass

    @property
    def value(self) -> int:
        return 1


def main():
    r = ReadOnly()
    r.value = 2
