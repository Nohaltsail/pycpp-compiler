def check_grade(score: int) -> void:
    if score >= 90:
        print("Grade: A")
    elif score >= 80:
        print("Grade: B")
    elif score >= 70:
        print("Grade: C")
    elif score >= 60:
        print("Grade: D")
    else:
        print("Grade: F")


def main() -> void:
    check_grade(95)
    check_grade(85)
    check_grade(75)
    check_grade(65)
    check_grade(55)
