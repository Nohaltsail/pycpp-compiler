class Person:
    name: str
    age: int

    def __init__(self, name, age):
        self.name = name
        self.age = age

    def greet(self):
        print(self.name)

    def introduce(self):
        print(self.age)


def main():
    p = Person("Alice", 30)
    p.greet()
    p.introduce()
