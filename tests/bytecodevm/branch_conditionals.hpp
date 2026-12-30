




TEST_BLOCK("Branch Conditionals and Control Flow") {

    TEST_BLOCK("If/Else_if/Else OK") {

      // if (True)
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0


        if(1) {
            c = 1
        }
        else if(2) {
            c = 2
        }
        else {
            c = 3
        }

        c
      )", makeNumber(1), compareValues);

      // Else if (True)
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0


        if(0) {
            c = 1
        }
        else if(2) {
            c = 2
        }
        else {
            c = 3
        }

        c
      )", makeNumber(2), compareValues);

      // Else Reached
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0


        if(0) {
            c = 1
        }
        else if(false) {
            c = 2
        }
        else {
            c = 3
        }

        c
      )", makeNumber(3), compareValues);

    }
TEST_BLOCK("Branches | If / Else If / Else") {

  // 1. if, condition true, no else
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0

    if (1) {
      c = 1
    }

    c
  )", makeNumber(1), compareValues);

  // 2. if, condition false, no else
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0

    if (0) {
      c = 1
    }

    c
  )", makeNumber(0), compareValues);

  // 3. if/else: each side taken once
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0

    if (1) {
      a = 1
    } else {
      a = 2
    }

    if (0) {
      b = 1
    } else {
      b = 2
    }

    array(a, b)
  )", make_arr({num(1), num(2)}), compareValues);

  // 4. an else-if chain: every branch and the else reached
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(n) {
      if (n < 1) {
        return 10
      } else if (n < 2) {
        return 20
      } else if (n < 3) {
        return 30
      } else {
        return 40
      }
    }

    array(f(0), f(1), f(2), f(3), f(100))
  )", make_arr({num(10), num(20), num(30), num(40), num(40)}), compareValues);

  // 5. nothing matches and there is no else
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0

    if (0) {
      c = 1
    } else if (0) {
      c = 2
    } else if (false) {
      c = 3
    }

    c
  )", makeNumber(0), compareValues);

  // 6. when several conditions are true only the first branch runs
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0

    if (1) {
      c = c + 1
    } else if (1) {
      c = c + 10
    } else if (1) {
      c = c + 100
    }

    decl a = c
    c = 0

    if (0) {
      c = c + 1
    } else if (1) {
      c = c + 10
    } else if (1) {
      c = c + 100
    }

    array(a, c)
  )", make_arr({num(1), num(10)}), compareValues);

  // 7. a branch changes the variable the next condition tests: the next condition must not run
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1

    if (x == 1) {
      x = 2
    } else if (x == 2) {
      x = 3
    } else if (x == 3) {
      x = 4
    }

    decl a = x

    if (x == 1) {
      x = 2
    } else if (x == 2) {
      x = 3
    } else if (x == 3) {
      x = 4
    }

    decl b = x

    if (x == 1) {
      x = 2
    } else if (x == 2) {
      x = 3
    } else if (x == 3) {
      x = 4
    }

    array(a, b, x)
  )", make_arr({num(2), num(3), num(4)}), compareValues);

  // 8. conditions are evaluated lazily, in order, and only until one is true
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    if (t(0)) {
      log.push("a")
    } else if (t(0)) {
      log.push("b")
    } else if (t(5)) {
      log.push("c")
    } else if (t(7)) {
      log.push("d")
    } else {
      log.push("e")
    }

    log.push("|")

    if (t(0)) {
      log.push("a")
    } else if (t(0)) {
      log.push("b")
    } else if (t(0)) {
      log.push("c")
    } else {
      log.push("e")
    }

    log
  )", make_arr({num(0), num(0), num(5), make_str("c"), make_str("|"), num(0), num(0), num(0), make_str("e")}), compareValues);

  // 9. truthiness of every kind of value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func truthy(v) {
      if (v) {
        return 1
      } else {
        return 0
      }
    }

    array(truthy(0), truthy(1), truthy(2), truthy(""), truthy("a"), truthy(null), truthy(true), truthy(false), truthy(array()), truthy(array(0)))
  )", make_arr({num(0), num(1), num(1), num(0), num(1), num(0), num(1), num(0), num(1), num(1)}), compareValues);


  // 10. comparison operators and arithmetic inside conditions
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = array()

    if (1 < 2) { r.push(1) } else { r.push(0) }
    if (2 < 2) { r.push(1) } else { r.push(0) }
    if (3 < 2) { r.push(1) } else { r.push(0) }
    if (1 <= 2) { r.push(1) } else { r.push(0) }
    if (2 <= 2) { r.push(1) } else { r.push(0) }
    if (3 <= 2) { r.push(1) } else { r.push(0) }
    if (1 > 2) { r.push(1) } else { r.push(0) }
    if (2 > 2) { r.push(1) } else { r.push(0) }
    if (3 > 2) { r.push(1) } else { r.push(0) }
    if (1 >= 2) { r.push(1) } else { r.push(0) }
    if (2 >= 2) { r.push(1) } else { r.push(0) }
    if (3 >= 2) { r.push(1) } else { r.push(0) }
    if (2 == 2) { r.push(1) } else { r.push(0) }
    if (1 == 2) { r.push(1) } else { r.push(0) }
    if ("a" == "a") { r.push(1) } else { r.push(0) }
    if ("a" == "b") { r.push(1) } else { r.push(0) }
    if (1 + 1 == 2) { r.push(1) } else { r.push(0) }
    if (2 * 3 == 6) { r.push(1) } else { r.push(0) }
    if (1 - 1 == 0) { r.push(1) } else { r.push(0) }
    if (1 + 2 * 3 == 7) { r.push(1) } else { r.push(0) }
    if ((1 + 2) * 3 == 9) { r.push(1) } else { r.push(0) }
    if (2 * 3 + 1 < 8) { r.push(1) } else { r.push(0) }
    if (2 * 3 + 1 < 7) { r.push(1) } else { r.push(0) }

    r
  )", make_arr({num(1), num(0), num(0), num(1), num(1), num(0), num(0), num(0), num(1), num(0), num(1), num(1), num(1), num(0), num(1), num(0), num(1), num(1), num(1), num(1), num(1), num(1), num(0)}), compareValues);

  // 11. logical operators, negation and parentheses inside conditions
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = array()

    if (0 && 1) { r.push(1) } else { r.push(0) }
    if (1 && 2) { r.push(1) } else { r.push(0) }
    if (0 || 0) { r.push(1) } else { r.push(0) }
    if (0 || 3) { r.push(1) } else { r.push(0) }
    if (!0) { r.push(1) } else { r.push(0) }
    if (!1) { r.push(1) } else { r.push(0) }
    if (!!2) { r.push(1) } else { r.push(0) }
    if (!!0) { r.push(1) } else { r.push(0) }
    if (1 && (0 || 1)) { r.push(1) } else { r.push(0) }
    if (0 || (1 && 0)) { r.push(1) } else { r.push(0) }
    if (!(0 || 0) && 1) { r.push(1) } else { r.push(0) }
    if (1 && 1 && 0) { r.push(1) } else { r.push(0) }
    if (0 || 0 || 5) { r.push(1) } else { r.push(0) }
    if (1 || 0 && 0) { r.push(1) } else { r.push(0) }
    if ((1)) { r.push(1) } else { r.push(0) }
    if (((0))) { r.push(1) } else { r.push(0) }
    if ((((2)))) { r.push(1) } else { r.push(0) }
    if ((0 || (0 || 3))) { r.push(1) } else { r.push(0) }
    if (!(1 && 1)) { r.push(1) } else { r.push(0) }
    if (!0 && !0) { r.push(1) } else { r.push(0) }
    if (0 && 1 || 1 && 1) { r.push(1) } else { r.push(0) }

    r
  )", make_arr({num(0), num(1), num(0), num(1), num(1), num(0), num(1), num(0), num(1), num(0), num(1), num(0), num(1), num(1), num(1), num(0), num(1), num(1), num(0), num(1), num(1)}), compareValues);

  // 12. short-circuit operators inside conditions
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    if (t(0) && t(1)) {
      log.push("A")
    }

    if (t(1) || t(2)) {
      log.push("B")
    }

    if (t(0) || t(0)) {
      log.push("C")
    } else if (t(1) && t(2)) {
      log.push("D")
    }

    log
  )", make_arr({num(0), num(1), make_str("B"), num(0), num(0), num(1), num(2), make_str("D")}), compareValues);

  // 13. an assignment and the comma operator as a condition
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0
    decl r = array()

    if (x = 5) {
      r.push(1)
    } else {
      r.push(2)
    }

    r.push(x)

    if (x = 0) {
      r.push(3)
    } else {
      r.push(4)
    }

    r.push(x)

    if (x = 7, 0) {
      r.push(5)
    } else {
      r.push(6)
    }

    r.push(x)
    r
  )", make_arr({num(1), num(5), num(4), num(0), num(6), num(7)}), compareValues);

  // 14. a ternary as a condition
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = array()
    decl c = 1

    if (1 ? 0 : 1) {
      r.push(1)
    } else {
      r.push(2)
    }

    if (0 ? 1 : 2) {
      r.push(3)
    } else {
      r.push(4)
    }

    if (c ? 0 : 5) {
      r.push(5)
    } else {
      r.push(6)
    }

    c = 0

    if (c ? 0 : 5) {
      r.push(7)
    } else {
      r.push(8)
    }

    r
  )", make_arr({num(2), num(3), num(6), num(7)}), compareValues);

  // 15. nested calls as conditions
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func is_even(n) {
      if (n < 1) {
        return 1
      } else {
        return is_odd(n - 1)
      }
    }

    func is_odd(n) {
      if (n < 1) {
        return 0
      } else {
        return is_even(n - 1)
      }
    }

    func inc(n) {
      return n + 1
    }

    func dbl(n) {
      return n * 2
    }

    decl r = array()

    if (is_even(dbl(inc(2)))) {
      r.push(1)
    } else {
      r.push(0)
    }

    if (is_even(inc(dbl(2)))) {
      r.push(1)
    } else {
      r.push(0)
    }

    if (is_odd(inc(dbl(2)))) {
      r.push(1)
    } else {
      r.push(0)
    }

    r
  )", make_arr({num(1), num(0), num(1)}), compareValues);

  // 16. array elements and string characters as conditions
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 2, 0)
    decl s = "abc"
    decl r = array()

    if (arr[0]) {
      r.push(1)
    } else if (arr[1] == 2) {
      r.push(2)
    } else {
      r.push(3)
    }

    if (arr[2]) {
      r.push(4)
    } else if (arr[0]) {
      r.push(5)
    } else {
      r.push(6)
    }

    if (s[0] == "b") {
      r.push(7)
    } else if (s[1] == "b") {
      r.push(8)
    } else {
      r.push(9)
    }

    if (s[2] == "c" && arr[1] == 2) {
      r.push(10)
    }

    r
  )", make_arr({num(2), num(6), num(8), num(10)}), compareValues);

  // 17. three levels of nested if/else: all eight combinations
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func g(a, b, c) {
      if (a) {
        if (b) {
          if (c) {
            return 1
          } else {
            return 2
          }
        } else {
          if (c) {
            return 3
          } else {
            return 4
          }
        }
      } else {
        if (b) {
          if (c) {
            return 5
          } else {
            return 6
          }
        } else {
          if (c) {
            return 7
          } else {
            return 8
          }
        }
      }
    }

    array(g(1, 1, 1), g(1, 1, 0), g(1, 0, 1), g(1, 0, 0), g(0, 1, 1), g(0, 1, 0), g(0, 0, 1), g(0, 0, 0))
  )", make_arr({num(1), num(2), num(3), num(4), num(5), num(6), num(7), num(8)}), compareValues);

  // 18. an else-if chain with a chain inside every branch: a 3x3 grid
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func h(x, y) {
      if (x < 1) {
        if (y < 1) {
          return 11
        } else if (y < 2) {
          return 12
        } else {
          return 13
        }
      } else if (x < 2) {
        if (y < 1) {
          return 21
        } else if (y < 2) {
          return 22
        } else {
          return 23
        }
      } else {
        if (y < 1) {
          return 31
        } else if (y < 2) {
          return 32
        } else {
          return 33
        }
      }
    }

    array(h(0, 0), h(0, 1), h(0, 5), h(1, 0), h(1, 1), h(1, 5), h(5, 0), h(5, 1), h(5, 5))
  )", make_arr({num(11), num(12), num(13), num(21), num(22), num(23), num(31), num(32), num(33)}), compareValues);

  // 19. 'else if' behaves the same as 'else { if }'
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(n) {
      if (n < 1) {
        return 1
      } else if (n < 2) {
        return 2
      } else if (n < 3) {
        return 3
      } else {
        return 4
      }
    }

    func g(n) {
      if (n < 1) {
        return 1
      } else {
        if (n < 2) {
          return 2
        } else {
          if (n < 3) {
            return 3
          } else {
            return 4
          }
        }
      }
    }

    array(f(0), g(0), f(1), g(1), f(2), g(2), f(3), g(3), f(9), g(9))
  )", make_arr({num(1), num(1), num(2), num(2), num(3), num(3), num(4), num(4), num(4), num(4)}), compareValues);

  // 20. the else belongs to the outer if when the inner if has no else
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func k(a, b) {
      decl c = 0

      if (a) {
        if (b) {
          c = 1
        }
      } else {
        c = 2
      }

      return c
    }

    array(k(1, 1), k(1, 0), k(0, 1), k(0, 0))
  )", make_arr({num(1), num(0), num(2), num(2)}), compareValues);

  // 21. a chain of 30 else-if branches
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(n) {
      if (n == 0) {
        return 100
      } else if (n == 1) {
        return 101
      } else if (n == 2) {
        return 102
      } else if (n == 3) {
        return 103
      } else if (n == 4) {
        return 104
      } else if (n == 5) {
        return 105
      } else if (n == 6) {
        return 106
      } else if (n == 7) {
        return 107
      } else if (n == 8) {
        return 108
      } else if (n == 9) {
        return 109
      } else if (n == 10) {
        return 110
      } else if (n == 11) {
        return 111
      } else if (n == 12) {
        return 112
      } else if (n == 13) {
        return 113
      } else if (n == 14) {
        return 114
      } else if (n == 15) {
        return 115
      } else if (n == 16) {
        return 116
      } else if (n == 17) {
        return 117
      } else if (n == 18) {
        return 118
      } else if (n == 19) {
        return 119
      } else if (n == 20) {
        return 120
      } else if (n == 21) {
        return 121
      } else if (n == 22) {
        return 122
      } else if (n == 23) {
        return 123
      } else if (n == 24) {
        return 124
      } else if (n == 25) {
        return 125
      } else if (n == 26) {
        return 126
      } else if (n == 27) {
        return 127
      } else if (n == 28) {
        return 128
      } else if (n == 29) {
        return 129
      } else {
        return 999
      }
    }

    decl i = 0
    decl sum = 0

    while (i < 31) {
      sum = sum + f(i)
      i = i + 1
    }

    array(f(0), f(15), f(29), f(30), f(1000), sum)
  )", make_arr({num(100), num(115), num(129), num(999), num(999), num(4434)}), compareValues);

  // 22. 40 nested ifs, each with its own else
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func d(k) {
      if (k > 0) {
        if (k > 1) {
          if (k > 2) {
            if (k > 3) {
              if (k > 4) {
                if (k > 5) {
                  if (k > 6) {
                    if (k > 7) {
                      if (k > 8) {
                        if (k > 9) {
                          if (k > 10) {
                            if (k > 11) {
                              if (k > 12) {
                                if (k > 13) {
                                  if (k > 14) {
                                    if (k > 15) {
                                      if (k > 16) {
                                        if (k > 17) {
                                          if (k > 18) {
                                            if (k > 19) {
                                              if (k > 20) {
                                                if (k > 21) {
                                                  if (k > 22) {
                                                    if (k > 23) {
                                                      if (k > 24) {
                                                        if (k > 25) {
                                                          if (k > 26) {
                                                            if (k > 27) {
                                                              if (k > 28) {
                                                                if (k > 29) {
                                                                  if (k > 30) {
                                                                    if (k > 31) {
                                                                      if (k > 32) {
                                                                        if (k > 33) {
                                                                          if (k > 34) {
                                                                            if (k > 35) {
                                                                              if (k > 36) {
                                                                                if (k > 37) {
                                                                                  if (k > 38) {
                                                                                    if (k > 39) {
                                                                                      return 1000
                                                                                    } else {
                                                                                      return 40
                                                                                    }
                                                                                  } else {
                                                                                    return 39
                                                                                  }
                                                                                } else {
                                                                                  return 38
                                                                                }
                                                                              } else {
                                                                                return 37
                                                                              }
                                                                            } else {
                                                                              return 36
                                                                            }
                                                                          } else {
                                                                            return 35
                                                                          }
                                                                        } else {
                                                                          return 34
                                                                        }
                                                                      } else {
                                                                        return 33
                                                                      }
                                                                    } else {
                                                                      return 32
                                                                    }
                                                                  } else {
                                                                    return 31
                                                                  }
                                                                } else {
                                                                  return 30
                                                                }
                                                              } else {
                                                                return 29
                                                              }
                                                            } else {
                                                              return 28
                                                            }
                                                          } else {
                                                            return 27
                                                          }
                                                        } else {
                                                          return 26
                                                        }
                                                      } else {
                                                        return 25
                                                      }
                                                    } else {
                                                      return 24
                                                    }
                                                  } else {
                                                    return 23
                                                  }
                                                } else {
                                                  return 22
                                                }
                                              } else {
                                                return 21
                                              }
                                            } else {
                                              return 20
                                            }
                                          } else {
                                            return 19
                                          }
                                        } else {
                                          return 18
                                        }
                                      } else {
                                        return 17
                                      }
                                    } else {
                                      return 16
                                    }
                                  } else {
                                    return 15
                                  }
                                } else {
                                  return 14
                                }
                              } else {
                                return 13
                              }
                            } else {
                              return 12
                            }
                          } else {
                            return 11
                          }
                        } else {
                          return 10
                        }
                      } else {
                        return 9
                      }
                    } else {
                      return 8
                    }
                  } else {
                    return 7
                  }
                } else {
                  return 6
                }
              } else {
                return 5
              }
            } else {
              return 4
            }
          } else {
            return 3
          }
        } else {
          return 2
        }
      } else {
        return 1
      }
    }

    array(d(0), d(5), d(39), d(40), d(100))
  )", make_arr({num(1), num(6), num(40), num(1000), num(1000)}), compareValues);

  // 23. classifying in a loop with if / else if / else and a flag that toggles
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl flag = 0
    decl odd = 0
    decl even = 0
    decl big = 0

    while (i < 20) {
      if (i >= 15) {
        big = big + 1
      } else if (flag) {
        odd = odd + 1
      } else {
        even = even + 1
      }

      if (flag) {
        flag = 0
      } else {
        flag = 1
      }

      i = i + 1
    }

    array(even, odd, big)
  )", make_arr({num(8), num(7), num(5)}), compareValues);

  // 24. break from an else-if inside a while
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl r = 0

    while (1) {
      if (i > 100) {
        break
      } else if (i * i > 50) {
        r = i
        break
      } else {
        i = i + 1
      }
    }

    array(r, i)
  )", make_arr({num(8), num(8)}), compareValues);

  // 25. continue inside the chain skips everything after it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl sum = 0
    decl skipped = 0

    while (i < 9) {
      i = i + 1

      if (i == 3) {
        skipped = skipped + 1
        continue
      } else if (i == 5) {
        skipped = skipped + 1
        continue
      }

      sum = sum + i
    }

    array(sum, skipped)
  )", make_arr({num(37), num(2)}), compareValues);

  // 26. break only leaves the inner loop; continue inside else-if
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl r = array()

    while (i < 3) {
      decl j = 0

      while (j < 10) {
        if (j == 3) {
          break
        } else if (j == i) {
          j = j + 1
          continue
        } else {
          r.push(i * 10 + j)
        }

        j = j + 1
      }

      i = i + 1
    }

    r
  )", make_arr({num(1), num(2), num(10), num(12), num(20), num(21)}), compareValues);

  // 27. return from inside nested ifs inside a loop
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func find(n) {
      decl i = 0

      while (i < 100) {
        if (i * i > n) {
          if (i > 5) {
            return i
          } else {
            return 500
          }
        }

        i = i + 1
      }

      return 999
    }

    array(find(10), find(50), find(100000))
  )", make_arr({num(500), num(8), num(999)}), compareValues);

  // 28. loops inside the branches of a chain
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func w(n) {
      if (n < 1) {
        decl i = 0

        while (i < 3) {
          i = i + 1
        }

        return i
      } else if (n < 2) {
        decl j = 10

        while (j > 7) {
          j = j - 1
        }

        return j
      } else {
        return n
      }
    }

    array(w(0), w(1), w(5))
  )", make_arr({num(3), num(7), num(5)}), compareValues);

  // 29. a program that starts with a while loop, and a function body that starts with one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    while (1) {
      break
    }

    func f() {
      while (1) {
        return 7
      }
    }

    decl g = lambda(n) {
      while (n < 3) {
        n = n + 1
      }
      return n
    }

    array(f(), g(0), g(5))
  )", make_arr({num(7), num(3), num(5)}), compareValues);

  // 30. a program that starts with an if/else
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    if (0) {
      1
    } else {
      2
    }

    func f(n) {
      if (n) {
        return 1
      } else {
        return 2
      }
    }

    array(f(1), f(0))
  )", make_arr({num(1), num(2)}), compareValues);

  // 31. ten thousand iterations through two alternating branches
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl flag = 0
    decl a = 0
    decl b = 0

    while (i < 10000) {
      if (flag) {
        a = a + 1
        flag = 0
      } else {
        b = b + 1
        flag = 1
      }

      i = i + 1
    }

    array(a, b)
  )", make_arr({num(5000), num(5000)}), compareValues);

  // 32. a decl in a branch shadows the outer variable only inside that branch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1
    decl r = array()

    if (1) {
      decl x = 2
      r.push(x)

      if (1) {
        decl x = 3
        r.push(x)
      }

      r.push(x)
    } else {
      decl x = 4
      r.push(x)
    }

    r.push(x)

    if (0) {
      decl x = 5
      r.push(x)
    } else if (1) {
      decl x = 6
      r.push(x)
    } else {
      decl x = 7
      r.push(x)
    }

    r.push(x)
    r
  )", make_arr({num(2), num(3), num(2), num(1), num(6), num(1)}), compareValues);

  // 33. assigning an outer variable from three levels down
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0
    decl y = 0

    if (1) {
      if (1) {
        if (1) {
          x = 5
        }
        x = x + 1
      }
      x = x * 2
    }

    if (0) {
      y = 1
    } else {
      if (0) {
        y = 2
      } else {
        y = 3
      }
    }

    array(x, y)
  )", make_arr({num(12), num(3)}), compareValues);

  // 34. a decl in a branch does not disturb a later decl of the same name; a branch decl shadows a parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl b = 1

    if (1) {
      decl b = 2
    }

    decl c = b

    func f(x) {
      if (x) {
        decl x = 5
        return x
      }
      return x
    }

    array(c, f(1), f(0))
  )", make_arr({num(1), num(5), num(0)}), compareValues);

  // 35. a thousand iterations with a decl and an array in every branch (scope leaks show up here)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl total = 0

    while (i < 1000) {
      if (i < 500) {
        decl a = array(i, 1)
        total = total + a[1]
      } else if (i < 900) {
        decl b = array(i)
        total = total + 2
      } else {
        decl c = array(1, 2, 3)
        total = total + c[2]
      }

      i = i + 1
    }

    total
  )", makeNumber(1600), compareValues);

  // 36. a lambda created in each branch captures that branch's variables
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make(n) {
      if (n < 1) {
        decl v = 10
        return lambda() {
          return v
        }
      } else if (n < 2) {
        decl v = 20
        return lambda() {
          return v + n
        }
      } else {
        decl v = 30
        return lambda() {
          return v * n
        }
      }
    }

    decl a = make(0)
    decl b = make(1)
    decl c = make(2)

    array(a(), b(), c())
  )", make_arr({num(10), num(21), num(60)}), compareValues);

  // 37. lambdas created in alternating branches inside a loop, called afterwards
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fs = array()
    decl i = 0

    while (i < 4) {
      decl k = i * 10

      if (k < 15) {
        decl v = k + 1
        fs.push(lambda() {
          return v
        })
      } else {
        decl w = k + 2
        fs.push(lambda() {
          return w
        })
      }

      i = i + 1
    }

    array(fs[0](), fs[1](), fs[2](), fs[3]())
  )", make_arr({num(1), num(11), num(22), num(32)}), compareValues);

  // 38. a function that falls off the end of an if returns null
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(n) {
      if (n) {
        return 1
      }
    }

    array(f(1), f(0))
  )", make_arr({num(1), makeNull()}), compareValues);

  // 39. branch bodies full of expression statements whose values are discarded
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      return 7
    }

    decl c = 0

    if (0) {
      1
    } else if (1) {
      1 + 2
      array(1, 2)
      "s"
      f()
      c = 4
      f()
    } else {
      9
    }

    c
  )", makeNumber(4), compareValues);

  // 40. empty blocks (drop this test if the grammar rejects them)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0

    if (1) {
    } else {
    }

    if (0) {
    } else if (1) {
    } else {
    }

    if (0) {
      c = 1
    } else if (1) {
    } else {
      c = 2
    }

    c
  )", makeNumber(0), compareValues);

  // 41. layout: braces and else on one line, on separate lines, and no spaces
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0
    decl d = 0

    if(1){c=1}else{c=2}

    if (0) {
      c = c + 10
    }else if (1) {
      c = c + 20
    }
    else {
      c = c + 30
    }

    if(0){d=1}
    else if(0){d=2}
    else{d=3}

    array(c, d)
  )", make_arr({num(21), num(3)}), compareValues);

  // 42. fibonacci with an if/else per call
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func fib(n) {
      if (n < 2) {
        return n
      } else {
        return fib(n - 1) + fib(n - 2)
      }
    }

    array(fib(0), fib(1), fib(2), fib(3), fib(4), fib(5), fib(6), fib(7), fib(8), fib(9), fib(10), fib(11), fib(12))
  )", make_arr({num(0), num(1), num(1), num(2), num(3), num(5), num(8), num(13), num(21), num(34), num(55), num(89), num(144)}), compareValues);

  // 43. gcd by subtraction: a three-way chain in a recursion
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func gcd(a, b) {
      if (a == b) {
        return a
      } else if (a > b) {
        return gcd(a - b, b)
      } else {
        return gcd(a, b - a)
      }
    }

    array(gcd(48, 18), gcd(17, 5), gcd(100, 75), gcd(7, 7))
  )", make_arr({num(6), num(1), num(25), num(7)}), compareValues);

  // 44. towers of hanoi: the number of moves
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func hanoi(n) {
      if (n < 1) {
        return 0
      } else {
        return 2 * hanoi(n - 1) + 1
      }
    }

    array(hanoi(0), hanoi(1), hanoi(3), hanoi(10))
  )", make_arr({num(0), num(1), num(7), num(1023)}), compareValues);

  // 45. the ackermann function: a chain that recurses in a condition-dependent argument
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func ack(m, n) {
      if (m < 1) {
        return n + 1
      } else if (n < 1) {
        return ack(m - 1, 1)
      } else {
        return ack(m - 1, ack(m, n - 1))
      }
    }

    array(ack(1, 5), ack(2, 3), ack(3, 3))
  )", make_arr({num(7), num(9), num(61)}), compareValues);

  // 46. fizzbuzz without a modulo operator
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 1
    decl c3 = 0
    decl c5 = 0
    decl out = array()

    while (i < 16) {
      c3 = c3 + 1
      c5 = c5 + 1

      if (c3 == 3 && c5 == 5) {
        out.push("FizzBuzz")
        c3 = 0
        c5 = 0
      } else if (c3 == 3) {
        out.push("Fizz")
        c3 = 0
      } else if (c5 == 5) {
        out.push("Buzz")
        c5 = 0
      } else {
        out.push(i)
      }

      i = i + 1
    }

    out
  )", make_arr({num(1), num(2), make_str("Fizz"), num(4), make_str("Buzz"), make_str("Fizz"), num(7), num(8), make_str("Fizz"), make_str("Buzz"), num(11), make_str("Fizz"), num(13), num(14), make_str("FizzBuzz")}), compareValues);

  // 47. a throw from three nested ifs, caught by the caller, two hundred times
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func deep(a, b, c) {
      if (a) {
        if (b) {
          if (c) {
            throw 3
          } else {
            return 2
          }
        } else {
          return 1
        }
      } else {
        return 0
      }
    }

    decl total = 0
    decl i = 0

    while (i < 200) {
      try {
        deep(1, 1, 1)
      } catch (e) {
        total = total + e
      }

      total = total + deep(1, 1, 0)
      i = i + 1
    }

    array(total, deep(1, 0, 1), deep(0, 1, 1))
  )", make_arr({num(1000), num(1), num(0)}), compareValues);

  // 48. a throw from inside a condition
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func thr() {
      throw 9
    }

    decl r = array()

    try {
      if (thr()) {
        r.push(1)
      } else {
        r.push(2)
      }
    } catch (e) {
      r.push(e)
    }

    try {
      if (0) {
        r.push(3)
      } else if (thr()) {
        r.push(4)
      } else {
        r.push(5)
      }
    } catch (e) {
      r.push(e + 1)
    }

    if (1) {
      r.push(6)
    } else {
      r.push(7)
    }

    r
  )", make_arr({num(9), num(10), num(6)}), compareValues);

  // 49. try and catch inside the branches, and an if inside a catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(n) {
      if (n < 1) {
        try {
          throw 1
        } catch (e) {
          if (e == 1) {
            return 10
          } else {
            return 20
          }
        }
      } else if (n < 2) {
        try {
          return 30
        } catch (e) {
          return 40
        }
      } else {
        try {
          throw n
        } catch (e) {
          if (e > 5) {
            return e * 2
          }
          return e
        }
      }
    }

    array(f(0), f(1), f(2), f(9))
  )", make_arr({num(10), num(30), num(2), num(18)}), compareValues);

  // 50. return from a try inside an if inside a while, called repeatedly
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func g(n) {
      decl i = 0

      while (i < 10) {
        if (i == n) {
          try {
            if (i > 3) {
              return i * 10
            }
          } catch (e) {
            return 0
          }
        }

        i = i + 1
      }

      return 99
    }

    array(g(2), g(5), g(5), g(50))
  )", make_arr({num(99), num(50), num(50), num(99)}), compareValues);

  // 51. break out of an if inside a try inside a while, and a throw from the same place
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = array()
    decl i = 0

    while (i < 10) {
      try {
        if (i == 4) {
          break
        } else if (i == 2) {
          throw i
        }

        r.push(i)
      } catch (e) {
        r.push(100 + e)
      }

      i = i + 1
    }

    r.push(i)
    r
  )", make_arr({num(0), num(1), num(102), num(3), num(4)}), compareValues);

}

}