class Animal:
    name: str
    age: int


class Dog(Animal):
    breed: str


def main():
    dog = Dog()
    dog.breed = "Golden Retriever"
    print(dog.breed)
