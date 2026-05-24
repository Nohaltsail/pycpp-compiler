class User:
    def __init__(self, name: str, age: int):
        print(name)
        print(age)


def main():
    User(age=20, name="Alice")
