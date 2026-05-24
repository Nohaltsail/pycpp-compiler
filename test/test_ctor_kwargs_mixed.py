class User:
    def __init__(self, name: str, age: int):
        print(name)
        print(age)


def main():
    User("Bob", age=31)
