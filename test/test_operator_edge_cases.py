def main():
    vals: dict[str, int] = {"a": 1}
    nums: list[int] = [1, 2, 3]

    print(-3 // 2)
    print(2**3**2)

    if "a" in vals:
        print("dict in")
    if 2 in nums:
        print("list in")

    try:
        assert False, "boom"
        print("bad")
    except Exception as e:
        print("assert ok")
