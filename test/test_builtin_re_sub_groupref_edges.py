import re


def main():
    s: str = re.sub("(ab)", "\\g<0>", "ab")
    print(s)

    bad_empty: bool = False
    try:
        re.sub("(ab)", "\\g<>", "ab")
    except Exception as err:
        bad_empty = True

    bad_oob_g: bool = False
    try:
        re.sub("(ab)", "\\g<99>", "ab")
    except Exception as err:
        bad_oob_g = True

    bad_oob_num: bool = False
    try:
        re.sub("(ab)", "\\99", "ab")
    except Exception as err:
        bad_oob_num = True

    bad_unknown_name: bool = False
    try:
        re.sub("(ab)", "\\g<missing>", "ab")
    except Exception as err:
        bad_unknown_name = True

    if bad_empty and bad_oob_g and bad_oob_num and bad_unknown_name:
        print("ok")
