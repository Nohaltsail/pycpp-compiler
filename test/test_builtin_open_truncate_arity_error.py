def main():
    with open("pycpp_tmp_open_truncate_arity.txt", "w+") as f:
        x = f.truncate(1, 2)
        print(x)
