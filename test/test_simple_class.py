class Animal:
    name: str
    age: int

    def __init__(self, name, age):
        self.name = name
        self.age = age


def main():
    animal = Animal("Leo", 10)
    print(animal.name)
