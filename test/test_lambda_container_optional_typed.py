def main():
    keep = lambda x:Optional[int]: x
    print(keep(None))
    print(keep(4))


