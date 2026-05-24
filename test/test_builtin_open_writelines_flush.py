def main():
    with open("pycpp_tmp_open_writelines.txt", "w") as f:
        lines: list[str] = ["hi", "-", "there"]
        f.writelines(lines)
        f.flush()

    with open("pycpp_tmp_open_writelines.txt", "r") as f:
        print(f.read())
