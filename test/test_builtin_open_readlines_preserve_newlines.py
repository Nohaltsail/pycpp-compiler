def main():
    with open("pycpp_tmp_readlines_keep_newlines.txt", "w") as f:
        f.write("x\ny\nz")

    with open("pycpp_tmp_readlines_keep_newlines.txt", "r") as f:
        lines: list[str] = f.readlines()
        print(len(lines[0]))
        print(len(lines[1]))
        print(len(lines[2]))
