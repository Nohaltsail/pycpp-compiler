class Rectangle:
    width: int
    height: int

    def __init__(self, w: int, h: int):
        self.width = w
        self.height = h

    @property
    def area(self) -> int:
        return self.width * self.height


def main():
    rect = Rectangle(3, 4)
    print(rect.area)
