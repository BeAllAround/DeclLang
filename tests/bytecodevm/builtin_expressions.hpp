
  TEST_BLOCK("Builtin Expression Literals") {

    TEST_BLOCK("Hash Table Expression Literals OK") {

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl t = {1 : 2}

        to_str(t)
      )", make_str("{1: 2}"), compareValues);
TEST_BLOCK("Hash Table Literal") {

  // 1. one entry, printed
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 2}

    to_str(t)
  )", make_str("{1: 2}"), compareValues);

  // Popped off the stack as discarded value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    to_str({1 : 2})
  )", make_str("{1: 2}"), compareValues);


  // Popped off the stack as discarded value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    {1 : 2}
  )", makeNull(), [](const Value& left, const Value&) {
    return left.type == ValueType::HashTable;
  });

  // Thrown
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl t = 0
      try {
        throw {1 : 2}
      } catch(e) {
        t = e
      }
      to_str(t)
  )", make_str("{1: 2}"), compareValues);


  // #112 Issue: Stack Cleared after the throw within the expression
  // Stack machine must be empty after the program execution.
  // Meaning no instruction are left to pop/push via LIFO
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl t = 0

      func boom() {
        throw 20
      }

      try {
        decl c = {1 : 2, 2: 3, 3: 4, 4: 5, 5: 6, 6: boom(), 7: 8}
      } catch(e) {
        t = e + 1
      }

      t
  )", makeNumber(21), compareValues);

  // 2. several entries, looked up
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 10, 2 : 20, 3 : 30}

    array(t[1], t[2], t[3])
  )", make_arr({num(10), num(20), num(30)}), compareValues);

  // 3. a missing key gives null
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 10}

    array(t[1], t[99])
  )", make_arr({num(10), makeNull()}), compareValues);

  // 4. string keys
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {"a" : 1, "b" : 2}

    array(t["a"], t["b"], t["c"])
  )", make_arr({num(1), num(2), makeNull()}), compareValues);

  // 5. the number 1 and the string "1" are different keys
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : "one", "1" : "two"}

    array(t[1], t["1"])
  )", make_arr({make_str("one"), make_str("two")}), compareValues);

  // 6. keys looked up by a computed value: arithmetic and string concatenation
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {2 : 7, "ab" : 8}

    array(t[1 + 1], t["a" + "b"])
  )", make_arr({num(7), num(8)}), compareValues);

  // 7. expressions as keys and as values
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 + 1 : 2 * 3, 3 : 4 - 1}

    array(t[2], t[3])
  )", make_arr({num(6), num(3)}), compareValues);

  // 8. a duplicate key: the last one wins
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 2, 1 : 3}

    t[1]
  )", makeNumber(3), compareValues);

  // 9. evaluation order: left to right, and each key before its value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl h = {f(1) : f(10), f(2) : f(20)}

    array(log, h[1], h[2])
  )", make_arr({make_arr({num(1), num(10), num(2), num(20)}), num(10), num(20)}), compareValues);

  // 10. a bare name as a key is an expression (its value), not a string
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl k = 5
    decl h = {k : 1}

    array(h[5], h["k"])
  )", make_arr({num(1), makeNull()}), compareValues);

  // 11. nested tables
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : {2 : 3}, 4 : {5 : 6}}

    array(t[1][2], t[4][5], t[1][5])
  )", make_arr({num(3), num(6), makeNull()}), compareValues);

  // 12. arrays inside a table, tables inside an array
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : array(1, 2, 3)}
    decl a = array({1 : 1}, {2 : 2})

    array(t[1][2], a[0][1], a[1][2])
  )", make_arr({num(3), num(1), num(2)}), compareValues);

  // 13. tables are references: a table stored in another table is the same table
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl inner = {1 : 1}
    decl t = {1 : inner}

    inner[2] = 5

    array(t[1][2], t[1][1])
  )", make_arr({num(5), num(1)}), compareValues);

  // 14. storing after the literal: overwrite one key, add another
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl h = {1 : 2}

    h[1] = 99
    h[2] = 7

    array(h[1], h[2])
  )", make_arr({num(99), num(7)}), compareValues);

  // 15. a literal as an argument, a return value, a ternary branch and the target of a subscript
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func get(t, k) {
      return t[k]
    }

    func make() {
      return {1 : 42}
    }

    decl c = 1 ? {1 : 100} : {1 : 200}

    array(get({5 : 6}, 5), make()[1], c[1], {7 : 8}[7])
  )", make_arr({num(6), num(42), num(100), num(8)}), compareValues);

  // 16. lambdas as values
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {
      1 : lambda() {
        return 7
      },
      2 : lambda(x) {
        return x * 2
      }
    }

    array(t[1](), t[2](21))
  )", make_arr({num(7), num(42)}), compareValues);

  // 17. ternaries inside a literal: in values, and as a key
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 1 ? 2 : 3, 4 : 0 ? 5 : 6, 1 ? 7 : 8 : 9}

    array(t[1], t[4], t[7], t[8])
  )", make_arr({num(2), num(6), num(9), makeNull()}), compareValues);

  // 18. the comma operator inside parentheses, in a key and in a value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : (1, 2), (3, 4) : 5}

    array(t[1], t[4], t[3])
  )", make_arr({num(2), num(5), makeNull()}), compareValues);

  // 19. a table captured by a lambda and changed through it (a global, and a local table per factory call)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl counts = {1 : 0, 2 : 0}

    decl bump = lambda(k) {
      counts[k] = counts[k] + 1
    }

    bump(1)
    bump(1)
    bump(2)

    func make() {
      decl local = {1 : 0}
      return lambda() {
        local[1] = local[1] + 1
        return local[1]
      }
    }

    decl f = make()
    decl g = make()

    array(counts[1], counts[2], f(), f(), g())
  )", make_arr({num(2), num(1), num(1), num(2), num(1)}), compareValues);

  // 20. a frequency count: a subscript inside the subscript of a store
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl data = array(1, 2, 3, 1, 2, 1)
    decl counts = {1 : 0, 2 : 0, 3 : 0}
    decl i = 0

    while (i < 6) {
      counts[data[i]] = counts[data[i]] + 1
      i = i + 1
    }

    array(counts[1], counts[2], counts[3])
  )", make_arr({num(3), num(2), num(1)}), compareValues);

  // 21. memoized fibonacci seeded from a literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl memo = {1 : 1, 2 : 1}

    decl fib = lambda(n) {
      if (memo[n]) {
        return memo[n]
      }
      decl v = fib(n - 1) + fib(n - 2)
      memo[n] = v
      return v
    }

    array(fib(10), fib(30), fib(40))
  )", make_arr({num(55), num(832040), num(102334155)}), compareValues);


  // 23. a table and a lambda that refer to each other (collector test)
  // This is not necessarily a collector test since the lambda doesn't capture here and, in fact, does the global/top level lookup
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 5}

    t[2] = lambda() {
      return t
    }

    t[2]()[1]
  )", makeNumber(5), compareValues);

  // 24. a literal per loop iteration, each captured by its own lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fs = array()
    decl i = 0

    while (i < 3) {
      decl k = i
      decl t = {k : k * 10}
      fs.push(lambda() {
        return t[k]
      })
      i = i + 1
    }

    array(fs[0](), fs[1](), fs[2]())
  )", make_arr({num(0), num(10), num(20)}), compareValues);

  // 25. printing: nested, and after a store
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = {1 : {2 : 3}}
    decl b = {1 : 2}

    b[1] = 5

    array(to_str(a), to_str(b))
  )", make_arr({make_str("{1: {2: 3}}"), make_str("{1: 5}")}), compareValues);

  // 26. an empty literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {}

    t[1] = 5
    t["a"] = 6

    array(t[1], t["a"], t[2])
  )", make_arr({num(5), num(6), makeNull()}), compareValues);

}
    }
TEST_BLOCK("Hash Table Literal | Evaluation Order") {

  // 1. a duplicate key with side effects: every entry runs in order, and the last one wins
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl h = {f(1) : f(10), f(1) : f(20)}

    array(log, h[1])
  )", make_arr({make_arr({num(1), num(10), num(1), num(20)}), num(20)}), compareValues);

  // 2. a duplicate at the end of three entries: order of the log, and who wins
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl h = {f(1) : f(10), f(2) : f(20), f(1) : f(30)}

    array(log, h[1], h[2])
  )", make_arr({make_arr({num(1), num(10), num(2), num(20), num(1), num(30)}), num(30), num(20)}), compareValues);

  // 3. a duplicate key written two different ways: the second entry wins
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl h = {1 : f(1), 0 + 1 : f(2)}

    array(log, h[1])
  )", make_arr({make_arr({num(1), num(2)}), num(2)}), compareValues);

  // 4. a duplicate with different value types
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl h = {1 : "a", 1 : 2, 2 : 3, 2 : "b"}

    array(h[1], h[2])
  )", make_arr({num(2), make_str("b")}), compareValues);

  // 5. several side effects inside one key
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl h = {f(1) + f(2) : f(3)}

    array(log, h[3])
  )", make_arr({make_arr({num(1), num(2), num(3)}), num(3)}), compareValues);

  // 6. a nested literal is evaluated in place, as part of its value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl h = {f(1) : {f(2) : f(3)}, f(4) : f(5)}

    array(log, h[1][2], h[4])
  )", make_arr({make_arr({num(1), num(2), num(3), num(4), num(5)}), num(3), num(5)}), compareValues);

  // 7. a literal between other call arguments
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl g = lambda(a, b, c) {
      return b
    }

    decl h = g(f(1), {f(2) : f(3)}, f(4))

    array(log, h[2])
  )", make_arr({make_arr({num(1), num(2), num(3), num(4)}), num(3)}), compareValues);

  // 8. a literal inside an array literal call, with arguments on both sides
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl a = array(f(1), {f(2) : f(3)}, f(4), {f(5) : f(6)})

    array(log, a[1][2], a[3][5])
  )", make_arr({make_arr({num(1), num(2), num(3), num(4), num(5), num(6)}), num(3), num(6)}), compareValues);

  // 9. subscript on a literal: the table first, then the index
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl v = {f(1) : f(2)}[f(1)]

    array(log, v)
  )", make_arr({make_arr({num(1), num(2), num(1)}), num(2)}), compareValues);

  // 10. a counter that keeps changing: the values show the order in which the entries ran
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl n = 0

    decl next = lambda() {
      n = n + 1
      return n
    }

    decl h = {next() : next(), next() : next(), next() : next()}

    array(h[1], h[3], h[5], h[2], n)
  )", make_arr({num(2), num(4), num(6), makeNull(), num(6)}), compareValues);

  // 11. the same counter, but the later entry overwrites the earlier one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl n = 0

    decl next = lambda() {
      n = n + 1
      return n
    }

    decl h = {1 : next(), 1 : next(), 1 : next()}

    array(h[1], n)
  )", make_arr({num(3), num(3)}), compareValues);

  // 12. literals in a loop: the order holds on every iteration
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl f = lambda(v) {
      log.push(v)
      return v
    }

    decl i = 0

    while (i < 3) {
      decl h = {f(i) : f(i * 10), f(i + 100) : f(i * 10 + 1)}
      i = i + 1
    }

    log
  )", make_arr({num(0), num(0), num(100), num(1), num(1), num(10), num(101), num(11), num(2), num(20), num(102), num(21)}), compareValues);

}

  }
