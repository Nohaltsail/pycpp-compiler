class Animal:
    name: str
    age: int

class Dog(Animal):
    breed: str
    name: str
    age: int
    
    def __init__(self, name, age, breed):
        self.name = name
        self.age = age
        self.breed = breed
    
    def bark(self):
        print(self.breed)

class MathHelper:
    private secret: int = 42
    public: int = 100
    
    static def add(a: int, b: int) -> int:
        return a + b
    
    static def multiply(a: int, b: int) -> int:
        return a * b

def main():
    dog = Dog("Buddy", 5, "Golden Retriever")
    dog.bark()
    
    result1 = MathHelper.add(10, 20)
    print(result1)
    
    result2 = MathHelper.multiply(5, 6)
    print(result2)