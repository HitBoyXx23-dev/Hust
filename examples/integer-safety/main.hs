module integer_safety

// Bootstrap integer arithmetic wraps at signed 64 bits.
fn main()
    min = 0 - 9223372036854775807 - 1
    if min / (0 - 1) == min and min % (0 - 1) == 0
        print("PASS: signed minimum division and remainder")
    else
        print("FAIL: signed minimum division and remainder")
    end
    if (0 - 7) / 3 == (0 - 2) and (0 - 7) % 3 == (0 - 1)
        print("PASS: signed division and remainder")
    else
        print("FAIL: signed division and remainder")
    end
    if 7 / (0 - 1) == (0 - 7) and 7 % (0 - 1) == 0
        print("PASS: ordinary division by negative one")
    else
        print("FAIL: ordinary division by negative one")
    end
end
