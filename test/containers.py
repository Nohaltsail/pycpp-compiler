def test_containers():
    # Test list
    numbers = [1, 2, 3, 4, 5]
    print(numbers[0])
    numbers.append(6)
    numbers.insert(0, 0)
    print(numbers[0])

    # Test tuple
    coords = (10, 20, 30)
    print(coords)

    # Test set
    unique_ids = {1, 2, 3, 4, 5}
    print(unique_ids)

    # Test dict
    person = {"name": "Alice", "age": 30, "city": "NYC"}
    print(person["name"])
    print(person["age"])

    # Test with functions
    numbers2 = get_numbers()
    print(numbers2[0])

    result = sum_list([1, 2, 3])
    print(result)


def get_numbers():
    return [10, 20, 30]


def sum_list(nums):
    total = 0
    i = 0
    while i < 3:
        total = total + nums[i]
        i = i + 1
    return total


def main():
    test_containers()
