def main():
    f = open("pycpp_tmp_open_closed.txt", "w")
    f.write("ok")
    f.close()

    caught: bool = False
    try:
        f.read()
    except Exception as err:
        caught = True

    if caught:
        print("ok")
