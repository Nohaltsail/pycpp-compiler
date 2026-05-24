def main():
    with open("pycpp_tmp_open_append.txt", "w") as f:
        f.write("a")

    with open("pycpp_tmp_open_append.txt", "a") as f:
        f.write("b")

    with open("pycpp_tmp_open_append.txt", "r") as f:
        print(f.read())
