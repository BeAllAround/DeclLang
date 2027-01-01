
TEST_BLOCK("Lambdas | Complex Capture Trees and Higher-Order Functions") {

  // 1. Pass-through capture: the middle lambdas never use a, b, c or d, but the innermost one reads all four from four different levels
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func outer() {
      decl a = 1
      decl b = 2

      return lambda() {
        decl c = 3

        return lambda() {
          decl d = 4

          return lambda() {
            return lambda() {
              return a * 1000 + b * 100 + c * 10 + d
            }
          }
        }
      }
    }

    outer()()()()()
  )", makeNumber(1234), compareValues);

  // 2. The same name declared at every level: each level sees its own, the innermost lambda sees the nearest one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func outer() {
      decl x = 1

      decl f = lambda() {
        decl x = 2

        decl g = lambda() {
          decl x = 3

          decl h = lambda() {
            return x
          }

          return array(x, h())
        }

        return array(x, g())
      }

      return array(x, f())
    }

    outer()
  )", make_arr({num(1), make_arr({num(2), make_arr({num(3), num(3)})})}), compareValues);

  // 3. Sibling lambdas at several depths registered in a global array, plus a value returned from the deepest call
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl reg = array()

    func build() {
      decl a = 1
      decl b = 10

      decl outer = lambda() {
        decl c = 100

        reg.push(lambda() { return a + c })

        decl mid = lambda() {
          decl d = 1000

          reg.push(lambda() { return b + d })
          reg.push(lambda() { return a + b + c + d })

          return lambda() {
            reg.push(lambda() { return a + d })

            return c + d
          }
        }

        return mid
      }

      decl m = outer()
      decl i = m()
      decl v = i()

      reg.push(v)
      return reg
    }

    build()

    array(reg[0](), reg[1](), reg[2](), reg[3](), reg[4])
  )", make_arr({num(101), num(1010), num(1111), num(1001), num(1100)}), compareValues);

  // 4. Many parameters at several levels plus many captures: checks that capture order and argument order do not get mixed up
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func wide(a, b, c, d, e) {
      decl f1 = 6
      decl f2 = 7

      return lambda(p, q, r) {
        return lambda(s) {
          return array(a, b, c, d, e, f1, f2, p, q, r, s)
        }
      }
    }

    wide(1, 2, 3, 4, 5)(8, 9, 10)(11)
  )", make_arr({num(1), num(2), num(3), num(4), num(5), num(6), num(7), num(8), num(9), num(10), num(11)}), compareValues);

  // 5. Currying four levels deep; partial applications are independent of each other
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl add4 = lambda(a) {
      return lambda(b) {
        return lambda(c) {
          return lambda(d) {
            return a + b * 10 + c * 100 + d * 1000
          }
        }
      }
    }

    decl add = add4(1)
    decl p = add(2)
    decl q = add(5)

    array(p(3)(4), p(7)(8), q(3)(4), add(0)(0)(0))
  )", make_arr({num(4321), num(8721), num(4351), num(1)}), compareValues);

  // 6. A parameter with the same name as a captured variable; the parameter wins inside, the capture wins elsewhere
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(x) {
      decl g = lambda(x) {
        return lambda(y) {
          return x * 10 + y
        }
      }

      decl h = lambda() {
        return x
      }

      return array(g(5)(1), h(), g(x)(x))
    }

    f(7)
  )", make_arr({num(51), num(7), num(77)}), compareValues);

  // 7. Composing lambdas: the result of compose is composed again
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl compose = lambda(f, g) {
      return lambda(x) {
        return f(g(x))
      }
    }

    decl inc = lambda(n) { return n + 1 }
    decl dbl = lambda(n) { return n * 2 }

    decl inc_then_dbl = compose(dbl, inc)
    decl dbl_then_inc = compose(inc, dbl)
    decl both = compose(inc_then_dbl, dbl_then_inc)

    array(inc_then_dbl(5), dbl_then_inc(5), both(5), compose(both, both)(1))
  )", make_arr({num(12), num(11), num(24), num(36)}), compareValues);

  // 8. twice(twice(...)): a captured lambda that captures a lambda that captures a lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl twice = lambda(f) {
      return lambda(x) {
        return f(f(x))
      }
    }

    decl inc = lambda(n) { return n + 1 }
    decl add4 = twice(twice(inc))
    decl add16 = twice(twice(twice(twice(inc))))

    array(twice(inc)(0), add4(0), add16(0), twice(twice(twice(inc)))(10))
  )", make_arr({num(2), num(4), num(16), num(18)}), compareValues);

  // 9. Church numerals: arithmetic made of nothing but nested lambdas
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl zero = lambda(f) {
      return lambda(x) { return x }
    }

    decl succ = lambda(n) {
      return lambda(f) {
        return lambda(x) {
          return f(n(f)(x))
        }
      }
    }

    decl add = lambda(a, b) {
      return lambda(f) {
        return lambda(x) {
          return a(f)(b(f)(x))
        }
      }
    }

    decl mul = lambda(a, b) {
      return lambda(f) {
        return a(b(f))
      }
    }

    decl to_int = lambda(n) {
      return n(lambda(k) { return k + 1 })(0)
    }

    decl one = succ(zero)
    decl two = succ(one)
    decl three = add(one, two)
    decl six = mul(two, three)
    decl nine = mul(three, three)

    array(to_int(zero), to_int(one), to_int(two), to_int(three), to_int(six), to_int(nine), to_int(add(six, nine)), to_int(mul(nine, six)))
  )", make_arr({num(0), num(1), num(2), num(3), num(6), num(9), num(15), num(54)}), compareValues);

  // 10. Continuation-passing style: every continuation captures the previous one and n
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func fact_cps(n, k) {
      if (n < 2) {
        return k(1)
      }

      return fact_cps(n - 1, lambda(r) { return k(r * n) })
    }

    array(fact_cps(5, lambda(x) { return x }), fact_cps(10, lambda(x) { return x + 1 }), fact_cps(1, lambda(x) { return x * 2 }))
  )", make_arr({num(120), num(3628801), num(2)}), compareValues);

  // 11. Three lambdas sharing one captured array: two independent groups of them
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make_counter(start) {
      decl state = array(start)

      decl inc = lambda() {
        state[0] = state[0] + 1
        return state[0]
      }

      decl dec = lambda() {
        state[0] = state[0] - 1
        return state[0]
      }

      decl get = lambda() {
        return state[0]
      }

      return array(inc, dec, get)
    }

    decl c1 = make_counter(10)
    decl c2 = make_counter(100)

    c1[0]()
    c1[0]()
    c1[1]()
    c2[1]()
    c2[1]()
    c2[1]()
    c1[0]()

    array(c1[2](), c2[2](), c1[0](), c2[1](), c1[2](), c2[2]())
  )", make_arr({num(12), num(97), num(13), num(96), num(13), num(96)}), compareValues);

  // 12. An object made of lambdas in a hash table, two instances that do not share state
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make_stack() {
      decl items = array()
      decl api = hash_table()

      api["push"] = lambda(v) {
        items.push(v)
        return items.size()
      }

      api["pop"] = lambda() {
        return items.pop()
      }

      api["size"] = lambda() {
        return items.size()
      }

      api["peek"] = lambda() {
        return items[items.size() - 1]
      }

      return api
    }

    decl s1 = make_stack()
    decl s2 = make_stack()

    s1["push"](1)
    s1["push"](2)
    s1["push"](3)
    s2["push"](100)

    decl popped = s1["pop"]()

    array(popped, s1["size"](), s1["peek"](), s2["size"](), s2["peek"](), s1["push"](9), s1["peek"](), s2["pop"](), s2["size"]())
  )", make_arr({num(3), num(2), num(2), num(1), num(100), num(3), num(9), num(100), num(0)}), compareValues);

  // 13. Memoized fibonacci: the memo table and the call counter are captured, and the lambda passes itself as an argument
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make_fib() {
      decl memo = hash_table()
      memo[1] = 1
      memo[2] = 1

      decl calls = array(0)

      decl fib = lambda(self, n) {
        calls[0] = calls[0] + 1

        if (memo[n] != null) {
          return memo[n]
        }

        decl v = self(self, n - 1) + self(self, n - 2)
        memo[n] = v
        return v
      }

      return array(fib, calls)
    }

    decl r = make_fib()
    decl f = r[0]

    array(f(f, 30), r[1][0], f(f, 10), r[1][0])
  )", make_arr({num(832040), num(57), num(55), num(58)}), compareValues);

  // 14. A recursive walk over a tree of arrays; the lambda passes itself and pushes into a captured array
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func analyze(tree) {
      decl order = array()

      decl walk = lambda(self, node) {
        if (node.size() == 0) {
          return 0
        }

        order.push(node[0])

        decl l = self(self, node[1])
        decl r = self(self, node[2])

        return node[0] + l + r
      }

      decl total = walk(walk, tree)
      return array(total, order)
    }

    decl leaf = array()

    decl t = array(1,
      array(2, array(4, leaf, leaf), leaf),
      array(3, array(5, leaf, leaf), array(6, array(7, leaf, leaf), leaf)))

    analyze(t)
  )", make_arr({num(28), make_arr({num(1), num(2), num(4), num(3), num(5), num(6), num(7)})}), compareValues);

  // 16. Closures created in a loop, in different branches, at different depths, called afterwards
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func build() {
      decl fs = array()
      decl total = 10
      decl i = 0

      while (i < 6) {
        decl k = i

        if (k < 2) {
          decl a = k * 100

          fs.push(lambda() { return a + total })
        } else if (k < 4) {
          decl b = k * 10

          fs.push(lambda() {
            return lambda() { return b + total + k }
          })
        } else {
          fs.push(lambda() { return k })
        }

        i = i + 1
      }

      return fs
    }

    decl fs = build()

    array(fs[0](), fs[1](), fs[2]()(), fs[3]()(), fs[4](), fs[5]())
  )", make_arr({num(10), num(110), num(32), num(43), num(4), num(5)}), compareValues);

  // 17. Thirty lambdas created in a loop, each with its own block variable and a shared parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func gen(base) {
      decl fs = array()
      decl i = 0

      while (i < 30) {
        decl m = i * 3

        fs.push(lambda(x) { return m + base + x })

        i = i + 1
      }

      return fs
    }

    decl fs = gen(1000)
    decl sum = 0
    decl j = 0

    while (j < 30) {
      sum = sum + fs[j](j)
      j = j + 1
    }

    array(sum, fs[0](0), fs[29](0))
  )", make_arr({num(31740), num(1000), num(1087)}), compareValues);

  // 18. Two hundred independent adders, alive long after the frames that created them are gone
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl make_adder = lambda(n) {
      return lambda(x) { return x + n }
    }

    decl adders = array()
    decl i = 0

    while (i < 200) {
      adders.push(make_adder(i))
      i = i + 1
    }

    decl sum = 0
    decl j = 0

    while (j < 200) {
      sum = sum + adders[j](j)
      j = j + 1
    }

    array(sum, adders[0](0), adders[199](1))
  )", make_arr({num(39800), num(0), num(200)}), compareValues);

  // 19. Lambdas created inside try and inside catch capture the right variables
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func handler() {
      decl fs = array()
      decl i = 0

      while (i < 4) {
        try {
          decl t = i + 100

          if (i == 1 || i == 3) {
            throw i * 7
          }

          fs.push(lambda() { return t })
        } catch (e) {
          fs.push(lambda() { return e })
        }

        i = i + 1
      }

      return fs
    }

    decl fs = handler()

    array(fs[0](), fs[1](), fs[2](), fs[3]())
  )", make_arr({num(100), num(7), num(102), num(21)}), compareValues);

  // 20. A throw that crosses three nested lambdas is caught in the outermost one; the captured log survives the unwind
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func risky() {
      decl log = array()

      decl level3 = lambda(n) {
        log.push(n)

        if (n > 2) {
          throw n * 10
        }

        return n
      }

      decl level2 = lambda(n) {
        log.push(n + 100)
        return level3(n + 1) + 1
      }

      decl level1 = lambda(n) {
        try {
          return level2(n) + level2(n + 1)
        } catch (e) {
          log.push(e)
          return e + 1000
        }
      }

      decl a = level1(0)
      decl b = level1(1)
      decl c = level1(2)

      return array(a, b, c, log)
    }

    risky()
  )", make_arr({num(5), num(1030), num(1030), make_arr({num(100), num(1), num(101), num(2), num(101), num(2), num(102), num(3), num(30), num(102), num(3), num(30)})}), compareValues);

  // 21. An iterator lambda with captured state; two iterators advance independently and stay exhausted
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func range(lo, hi) {
      decl state = array(lo)

      return lambda() {
        if (state[0] >= hi) {
          return null
        }

        decl v = state[0]
        state[0] = v + 1
        return v
      }
    }

    decl it = range(3, 7)
    decl it2 = range(10, 12)
    decl out = array()
    decl v = it()

    while (v != null) {
      out.push(v)
      out.push(it2())
      v = it()
    }

    out
  )", make_arr({num(3), num(10), num(4), num(11), num(5), makeNull(), num(6), makeNull()}), compareValues);

  // 22. map, filter and reduce written as lambdas, with lambdas that capture the caller's parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl map = lambda(xs, f) {
      decl out = array()
      decl i = 0

      while (i < xs.size()) {
        out.push(f(xs[i]))
        i = i + 1
      }

      return out
    }

    decl filter = lambda(xs, p) {
      decl out = array()
      decl i = 0

      while (i < xs.size()) {
        if (p(xs[i])) {
          out.push(xs[i])
        }

        i = i + 1
      }

      return out
    }

    decl reduce = lambda(xs, f, init) {
      decl acc = init
      decl i = 0

      while (i < xs.size()) {
        acc = f(acc, xs[i])
        i = i + 1
      }

      return acc
    }

    func pipeline(k) {
      decl nums = array(1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
      decl scaled = map(nums, lambda(n) { return n * k })
      decl big = filter(scaled, lambda(n) { return n > k * 4 })

      return reduce(big, lambda(a, n) { return a + n }, 0)
    }

    array(pipeline(1), pipeline(3), pipeline(0))
  )", make_arr({num(45), num(135), num(0)}), compareValues);

  // 23. A map inside a map: the inner lambda captures the outer lambda's parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl map = lambda(xs, f) {
      decl out = array()
      decl i = 0

      while (i < xs.size()) {
        out.push(f(xs[i]))
        i = i + 1
      }

      return out
    }

    map(array(1, 2, 3), lambda(r) {
      return map(array(1, 2, 3), lambda(c) {
        return r * c
      })
    })
  )", make_arr({make_arr({num(1), num(2), num(3)}), make_arr({num(2), num(4), num(6)}), make_arr({num(3), num(6), num(9)})}), compareValues);

  // 24. Sorting with a comparator lambda; a comparator that captures a counter array
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func sort(xs, less) {
      decl n = xs.size()
      decl i = 0

      while (i < n) {
        decl j = 0

        while (j < n - 1 - i) {
          if (less(xs[j + 1], xs[j])) {
            decl t = xs[j]
            xs[j] = xs[j + 1]
            xs[j + 1] = t
          }

          j = j + 1
        }

        i = i + 1
      }

      return xs
    }

    decl asc = lambda(a, b) { return a < b }
    decl desc = lambda(a, b) { return a > b }

    decl calls = array(0)

    decl counting = lambda(a, b) {
      calls[0] = calls[0] + 1
      return a < b
    }

    decl s1 = sort(array(5, 3, 8, 1, 9, 2), asc)
    decl s2 = sort(array(5, 3, 8, 1, 9, 2), desc)
    decl s3 = sort(array(6, 5, 4, 3, 2, 1), counting)

    array(s1, s2, s3, calls[0])
  )", make_arr({make_arr({num(1), num(2), num(3), num(5), num(8), num(9)}), make_arr({num(9), num(8), num(5), num(3), num(2), num(1)}), make_arr({num(1), num(2), num(3), num(4), num(5), num(6)}), num(15)}), compareValues);

  // 25. A lambda selected with a ternary, then called; both branches capture different parameters
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func pick(c, a, b) {
      decl f = c ? lambda() { return a } : lambda() { return b }

      return f
    }

    array(pick(1, 10, 20)(), pick(0, 10, 20)(), pick(1, 1, 2)() + pick(0, 1, 2)())
  )", make_arr({num(10), num(20), num(3)}), compareValues);

  // 26. Global variables stay live through three nested lambdas (globals are not captured)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl counter = 0

    decl bump = lambda() {
      counter = counter + 1

      return lambda() {
        counter = counter * 2

        return lambda() {
          counter = counter + 10
          return counter
        }
      }
    }

    decl x = bump()()()
    decl y = bump()()()

    array(x, y, counter)
  )", make_arr({num(12), num(36), num(36)}), compareValues);

  // 27. The array is changed after the lambda captured it: the lambda sees the new contents
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func watch() {
      decl data = array(1, 2, 3)

      decl total = lambda() {
        decl s = 0
        decl i = 0

        while (i < data.size()) {
          s = s + data[i]
          i = i + 1
        }

        return s
      }

      decl before = total()

      data.push(10)
      data[0] = 100

      decl after = total()

      return array(before, after)
    }

    watch()
  )", make_arr({num(6), num(115)}), compareValues);

  // 29. Calling a lambda expression directly (drop this test if your grammar rejects it)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = lambda(a) { return lambda(b) { return a + b } }(1)(2)

    r
  )", makeNumber(3), compareValues);

  // 30. A chain of 40 nested lambdas; the innermost reads a variable from every level
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func chain() {
      decl v0 = 1

      return lambda() {
        decl v1 = 2

        return lambda() {
          decl v2 = 5

          return lambda() {
            decl v3 = 10

            return lambda() {
              decl v4 = 17

              return lambda() {
                decl v5 = 26

                return lambda() {
                  decl v6 = 37

                  return lambda() {
                    decl v7 = 50

                    return lambda() {
                      decl v8 = 65

                      return lambda() {
                        decl v9 = 82

                        return lambda() {
                          decl v10 = 101

                          return lambda() {
                            decl v11 = 122

                            return lambda() {
                              decl v12 = 145

                              return lambda() {
                                decl v13 = 170

                                return lambda() {
                                  decl v14 = 197

                                  return lambda() {
                                    decl v15 = 226

                                    return lambda() {
                                      decl v16 = 257

                                      return lambda() {
                                        decl v17 = 290

                                        return lambda() {
                                          decl v18 = 325

                                          return lambda() {
                                            decl v19 = 362

                                            return lambda() {
                                              decl v20 = 401

                                              return lambda() {
                                                decl v21 = 442

                                                return lambda() {
                                                  decl v22 = 485

                                                  return lambda() {
                                                    decl v23 = 530

                                                    return lambda() {
                                                      decl v24 = 577

                                                      return lambda() {
                                                        decl v25 = 626

                                                        return lambda() {
                                                          decl v26 = 677

                                                          return lambda() {
                                                            decl v27 = 730

                                                            return lambda() {
                                                              decl v28 = 785

                                                              return lambda() {
                                                                decl v29 = 842

                                                                return lambda() {
                                                                  decl v30 = 901

                                                                  return lambda() {
                                                                    decl v31 = 962

                                                                    return lambda() {
                                                                      decl v32 = 1025

                                                                      return lambda() {
                                                                        decl v33 = 1090

                                                                        return lambda() {
                                                                          decl v34 = 1157

                                                                          return lambda() {
                                                                            decl v35 = 1226

                                                                            return lambda() {
                                                                              decl v36 = 1297

                                                                              return lambda() {
                                                                                decl v37 = 1370

                                                                                return lambda() {
                                                                                  decl v38 = 1445

                                                                                  return lambda() {
                                                                                    decl v39 = 1522

                                                                                    return lambda() {
                                                                                      decl v40 = 1601

                                                                                      return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20 + v21 + v22 + v23 + v24 + v25 + v26 + v27 + v28 + v29 + v30 + v31 + v32 + v33 + v34 + v35 + v36 + v37 + v38 + v39 + v40
                                                                                    }
                                                                                  }
                                                                                }
                                                                              }
                                                                            }
                                                                          }
                                                                        }
                                                                      }
                                                                    }
                                                                  }
                                                                }
                                                              }
                                                            }
                                                          }
                                                        }
                                                      }
                                                    }
                                                  }
                                                }
                                              }
                                            }
                                          }
                                        }
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }

    chain()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()
  )", makeNumber(22181), compareValues);

}
