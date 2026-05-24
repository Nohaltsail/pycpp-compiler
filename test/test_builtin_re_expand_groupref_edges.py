import re


def main():
    p = re.compile("(?P<word>[a-z]+)([0-9]+)?")
    m = p.search("ab")
    if m != None:
        print(m.expand("\\g<0>"))

        bad_empty: bool = False
        try:
            m.expand("\\g<>")
        except Exception as err:
            bad_empty = True

        bad_oob_g: bool = False
        try:
            m.expand("\\g<99>")
        except Exception as err:
            bad_oob_g = True

        bad_oob_num: bool = False
        try:
            m.expand("\\99")
        except Exception as err:
            bad_oob_num = True

        bad_unknown_name: bool = False
        try:
            m.expand("\\g<missing>")
        except Exception as err:
            bad_unknown_name = True

        if bad_empty and bad_oob_g and bad_oob_num and bad_unknown_name:
            print("ok")
