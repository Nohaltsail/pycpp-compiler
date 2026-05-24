class Animal:
    name: str
    age: int

class Dog(Animal):
    breed: str
    
    def __init__(self, name, age, breed):
        self.name = name
        self.age = age
        self.breed = breed
    
    def bark(self):
        print(self.breed)

class BankAccount:
    __owner: str
    _balance: int
    account_number: int
    
    def __init__(self, owner, account_number):
        self.__owner = owner
        self._balance = 0
        self.account_number = account_number
    
    def deposit(self, amount):
        self._balance = self._balance + amount
    
    def get_balance(self) -> int:
        return self._balance
    
    static def calculate_interest(amount: int, rate: float) -> float:
        return amount * rate

def main():
    dog = Dog("Buddy", 5, "Golden Retriever")
    dog.bark()
    
    account = BankAccount("Alice", 12345)
    account.deposit(100)
    balance = account.get_balance()
    print(balance)
    
    interest = BankAccount.calculate_interest(100, 0.05)
    print(interest)