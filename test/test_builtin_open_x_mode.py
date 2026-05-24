def main():
    path: str = "pycpp_tmp_open_x_mode.txt"
    try:
        with open(path, "x") as f:
            f.write("once")
    except Exception as err:
        pass

    caught: bool = False
    try:
        open(path, "x")
    except Exception as err:
        caught = True

    if caught:
        print("ok")

    path2: str = "pycpp_tmp_open_x_plus_mode.txt"
    xplus_value: str = ""
    try:
        with open(path2, "x+") as f2:
            f2.write("ab")
            f2.seek(0)
            xplus_value = f2.read()
    except Exception as err:
        with open(path2, "r") as f2:
            xplus_value = f2.read()

    print(xplus_value)
