class User:
    name: str
    age: int

    def __init__(self, name: str, age: int):
        self.name = name
        self.age = age


def main():
    u = User(name="Alice", years=20)
    print(u.name)
