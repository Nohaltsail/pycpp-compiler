def main():
    nums: list[int] = [1, 2, 3]
    text: str = "abc"

    rev_nums: list[int] = reversed(nums)
    rev_text: str = reversed(text)

    print(rev_nums[0])
    print(rev_nums[2])
    print(rev_text)
