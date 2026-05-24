class Temperature:
    _c: int

    def __init__(self):
        self._c = 0

    @property
    def celsius(self) -> int:
        return self._c

    @celsius.setter
    def celsius(self, value: int):
        self._c = value


def main():
    t = Temperature()
    t.celsius = 25
    print(t.celsius)
