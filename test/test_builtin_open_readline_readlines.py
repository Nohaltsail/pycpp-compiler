def main():
    with open("pycpp_tmp_open_lines.txt", "w") as f:
        f.write("x\ny\nz")

    with open("pycpp_tmp_open_lines.txt", "r") as f:
        print(f.readline())

    with open("pycpp_tmp_open_lines.txt", "r") as f:
        lines: list[str] = f.readlines()
        print(len(lines))
