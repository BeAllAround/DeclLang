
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

  TEST_BLOCK("Array Expression Literals OK") {

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [1, 2, 3]
  )", make_arr({ num(1), num(2), num(3) }), compareValues);

  // Hash Table inside the array expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    to_str([1, 2, 3, {1: 2}])
  )", make_str("[1, 2, 3, {1: 2}]"), compareValues);
  // And the other way around
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    to_str([1, 2, 3, {1: [1, 2]}])
  )", make_str("[1, 2, 3, {1: [1, 2]}]"), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    to_str([{1: 2}, {2: 3}, {3: 4}])
  )", make_str("[{1: 2}, {2: 3}, {3: 4}]"), compareValues);

  // 1. A single element, and an empty literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [7]
  )", make_arr({num(7)}), compareValues);

  // 2. The empty literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    []
  )", make_arr({}), compareValues);

  // 3. Strings, including the empty string
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    ["a", "bc", ""]
  )", make_arr({make_str("a"), make_str("bc"), make_str("")}), compareValues);

  // 4. Mixed element types, including null and a nested literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [1, "two", [3], null]
  )", make_arr({num(1), make_str("two"), make_arr({num(3)}), makeNull()}), compareValues);

  // 5. Nested literals, including empty ones, at several depths
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [[1, 2], [3, [4, 5]], []]
  )", make_arr({make_arr({num(1), num(2)}), make_arr({num(3), make_arr({num(4), num(5)})}), make_arr({})}), compareValues);

  // 6. Strings that contain brackets and commas must not confuse the parser
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    ["]", "[", ",", "a,b", "[1,2]", "[", "]]"]
  )", make_arr({make_str("]"), make_str("["), make_str(","), make_str("a,b"), make_str("[1,2]"), make_str("["), make_str("]]")}), compareValues);

  // 7. A trailing comma OK
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [1, 2, 3,]
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // 8. Layout: one element per line, comments between elements, nested literal across lines
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = [
      1,   // one
      2,
      // a full comment line
      [3,
       4],
      5
    ]

    r
  )", make_arr({num(1), num(2), make_arr({num(3), num(4)}), num(5)}), compareValues);

  // 9. Nested eleven levels deep next to an empty one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [[[[[[[[[[[1]]]]]]]]]], []]
  )", make_arr({make_arr({make_arr({make_arr({make_arr({make_arr({make_arr({make_arr({make_arr({make_arr({make_arr({num(1)})})})})})})})})})}), make_arr({})}), compareValues);

  // 10. Arithmetic and parentheses as elements
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [1 + 1, 2 * 3, 10 - 4, (1 + 2) * 3, 2 * 3 + 1]
  )", make_arr({num(2), num(6), num(6), num(9), num(7)}), compareValues);

  // 11. Variables and calls as elements
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 5

    func f(n) {
      return n * 2
    }

    decl r = [x, f(x), f(f(x)), x + f(1)]

    r
  )", make_arr({num(5), num(10), num(20), num(7)}), compareValues);

  // 12. The comma operator inside parentheses is one element; bare commas separate
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    [(1, 2), (3, 4, 5), 6]
  )", make_arr({num(2), num(5), num(6)}), compareValues);

  // 13. A ternary as an element, and a literal as a ternary branch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1
    decl r = c ? [1, 2] : [3]

    array([c ? 10 : 20, c ? 0 : 1, 7], r.size(), (c ? [] : [9]).size())
  )", make_arr({make_arr({num(10), num(0), num(7)}), num(2), num(0)}), compareValues);

  // 14. Literals inside literals inside calls: f([1, [2, 3]], [4])
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(a, b) {
      return array(a[1][0], a[1][1], b[0], a.size())
    }

    f([1, [2, 3]], [4])
  )", make_arr({num(2), num(3), num(4), num(2)}), compareValues);

  // 15. Elements are evaluated left to right
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    decl r = [t(1), t(2), t(3), t(4)]

    array(r, log)
  )", make_arr({make_arr({num(1), num(2), num(3), num(4)}), make_arr({num(1), num(2), num(3), num(4)})}), compareValues);

  // 16. Nested literals are also evaluated left to right, depth first
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    decl r = [[t(1), t(2)], t(3), [t(4), [t(5)]], t(6)]

    array(r, log)
  )", make_arr({make_arr({make_arr({num(1), num(2)}), num(3), make_arr({num(4), make_arr({num(5)})}), num(6)}), make_arr({num(1), num(2), num(3), num(4), num(5), num(6)})}), compareValues);

  // 17. Assignments as elements: every element sees the effect of the earlier ones (the semicolon keeps the literal from reading as a subscript of the line above)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0;

    [x = 1, x = x + 10, x, x = x * 2, x]
  )", make_arr({num(1), num(11), num(11), num(22), num(22)}), compareValues);

  // 18. Calls with side effects as elements, and as the arguments of a call inside an element
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    decl add = lambda(a, b) {
      return a + b
    }

    decl r = [add(t(1), t(2)), t(add(t(3), t(4))), [t(5), add(t(6), t(7))]]

    array(r, log)
  )", make_arr({make_arr({num(3), num(7), make_arr({num(5), num(13)})}), make_arr({num(1), num(2), num(3), num(4), num(7), num(5), num(6), num(7)})}), compareValues);

  // 19. A throw in the middle of a literal: the array is never built, earlier elements did run, later did not, and a new literal works afterwards
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    func thr() {
      throw 9
    }

    decl r = array()

    try {
      decl a = [t(1), t(2), thr(), t(3)]
      r.push(1)
    } catch (e) {
      r.push(e)
    }

    array(r, log, [4, 5, 6])
  )", make_arr({make_arr({num(9)}), make_arr({num(1), num(2)}), make_arr({num(4), num(5), num(6)})}), compareValues);

  // 20. A throw from a deeply nested element, a hundred iterations: the stack stays clean (three of them throw)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func g(i) {
      if (i == 3 || i == 50 || i == 99) {
        throw i
      }

      return i
    }

    decl caught = 0
    decl sum = 0
    decl i = 0

    while (i < 100) {
      try {
        decl a = [i, [i, g(i), i], i]
        sum = sum + a[1][1]
      } catch (e) {
        caught = caught + 1
      }

      i = i + 1
    }

    array(caught, sum)
  )", make_arr({num(3), num(4798)}), compareValues);

  // 21. Subscripting a literal directly, including a nested one and a literal as the index
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array([10, 20, 30][1], [10, 20, 30][0], [10, 20, 30][2], [[1, 2], [3, 4]][1][0], [1, 2, 3][1 + 1], [5, 6, 7][[0, 1][1]])
  )", make_arr({num(20), num(10), num(30), num(3), num(3), num(6)}), compareValues);

  // 22. Methods on literals
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array([1, 2, 3].size(), [].size(), [[], []].size(), [[1, 2, 3], [4]][0].size())
  )", make_arr({num(3), num(0), num(2), num(3)}), compareValues);

  // 23. Lambdas inside a literal, and calling one straight out of a literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fs = [lambda() { return 7 }, lambda(a) { return a * 2 }]

    array(fs[0](), fs[1](21), [lambda() { return 1 }][0]())
  )", make_arr({num(7), num(42), num(1)}), compareValues);

  // 24. Literals as arguments and return values
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func sum(xs) {
      decl s = 0
      decl i = 0

      while (i < xs.size()) {
        s = s + xs[i]
        i = i + 1
      }

      return s
    }

    func pair(a, b) {
      return [a, b]
    }

    func swap(p) {
      return [p[1], p[0]]
    }

    array(sum([1, 2, 3, 4]), sum([]), pair(1, 2), swap(pair(3, 4)), sum(swap([5, 6])))
  )", make_arr({num(10), num(0), make_arr({num(1), num(2)}), make_arr({num(4), num(3)}), num(11)}), compareValues);

  // 25. A literal in a hash table and a hash table in a literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = {"a": [1, 2], "b": [[3], [4, 5]]}
    decl l = [{1 : 2}, {"k" : [9]}]

    array(t["a"][1], t["b"][1][1], t["b"].size(), l[0][1], l[1]["k"][0])
  )", make_arr({num(2), num(5), num(2), num(2), num(9)}), compareValues);

  // 26. Arrays and literals are truthy, even the empty one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = []

    if ([]) { r.push(1) } else { r.push(0) }
    if ([0]) { r.push(1) } else { r.push(0) }
    if ([[]]) { r.push(1) } else { r.push(0) }

    r
  )", make_arr({num(1), num(1), num(1)}), compareValues);

  // 27. A literal as a statement is evaluated and discarded, the stack stays balanced (semicolons make the statements unambiguous)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0;
    [1, 2, 3];
    c = c + 1;
    [[1], [2]];
    c = c + 1;
    [];
    c
  )", makeNumber(2), compareValues);

  // #112 Issue Stack cleared and normal execution continued
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() {
      throw 7
    }

    decl c = 0

    try {
      [1, 2, 3, 4, boom()]
    } catch(e) {
      c = e + 1
    }
    
    c
  )", makeNumber(8), compareValues);

  // 28. Every evaluation creates a new array; an alias shares it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make() {
      return [1, 2]
    }

    decl a = make()
    decl b = make()
    decl alias = a

    a[0] = 100
    a.push(3)

    array(a, b, make(), alias)
  )", make_arr({make_arr({num(100), num(2), num(3)}), make_arr({num(1), num(2)}), make_arr({num(1), num(2)}), make_arr({num(100), num(2), num(3)})}), compareValues);

  // 29. A literal evaluated in a loop gives a fresh array each time; changing one row changes only that row
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl rows = []
    decl i = 0

    while (i < 3) {
      rows.push([i, i * i])
      i = i + 1
    }

    rows[0][1] = 50

    rows
  )", make_arr({make_arr({num(0), num(50)}), make_arr({num(1), num(1)}), make_arr({num(2), num(4)})}), compareValues);

  // 30. Mutating a literal: store, push, and a store that reads the array itself
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = [1, 2, 3]

    a[0] = 9
    a.push(4)
    a[a.size() - 1] = a[0] + a[1]

    a
  )", make_arr({num(9), num(2), num(3), num(11)}), compareValues);

  // 32. A literal that is created again in every iteration of a loop condition and body
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl total = 0
    decl i = 0

    while (i < [5, 6, 7].size()) {
      total = total + [5, 6, 7][i]
      i = i + 1
    }

    total
  )", makeNumber(18), compareValues);

  // 33. Captured by lambdas: a literal of lambdas that read a literal, changed after they were made
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      decl data = [1, 2, 3]

      decl fs = [lambda() { return data[0] }, lambda() { return data[2] }, lambda(i) { return data[i] }]

      data[0] = 10

      return [fs[0](), fs[1](), fs[2](1), data.size()]
    }

    f()
  )", make_arr({num(10), num(3), num(2), num(3)}), compareValues);

  // 34. Matrix multiplication written with literals
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func matmul(a, b) {
      decl n = a.size()
      decl out = []
      decl i = 0

      while (i < n) {
        decl row = []
        decl j = 0

        while (j < n) {
          decl s = 0
          decl k = 0

          while (k < n) {
            s = s + a[i][k] * b[k][j]
            k = k + 1
          }

          row.push(s)
          j = j + 1
        }

        out.push(row)
        i = i + 1
      }

      return out
    }

    decl m = [[1, 2], [3, 4]]

    array(matmul(m, [[5, 6], [7, 8]]), matmul(m, [[1, 0], [0, 1]]), matmul([[1, 2, 3], [4, 5, 6], [7, 8, 9]], [[1, 0, 0], [0, 2, 0], [0, 0, 3]]))
  )", make_arr({make_arr({make_arr({num(19), num(22)}), make_arr({num(43), num(50)})}), make_arr({make_arr({num(1), num(2)}), make_arr({num(3), num(4)})}), make_arr({make_arr({num(1), num(4), num(9)}), make_arr({num(4), num(10), num(18)}), make_arr({num(7), num(16), num(27)})})}), compareValues);

  // 35. Building arrays by recursion: a literal returned from the base case
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func range(n) {
      if (n < 1) {
        return []
      }

      decl r = range(n - 1)
      r.push(n)
      return r
    }

    array(range(0), range(1), range(6))
  )", make_arr({make_arr({}), make_arr({num(1)}), make_arr({num(1), num(2), num(3), num(4), num(5), num(6)})}), compareValues);

  // 36. Bracket matching with an array used as a stack, inputs written as literals
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func balanced(tokens) {
      decl stack = []
      decl i = 0

      while (i < tokens.size()) {
        decl t = tokens[i]

        if (t == "<" || t == "[") {
          stack.push(t)
        } else {
          if (stack.size() == 0) {
            return 0
          }

          decl top = stack.pop()

          if (t == ">" && top != "<") {
            return 0
          }

          if (t == "]" && top != "[") {
            return 0
          }
        }

        i = i + 1
      }

      return stack.size() == 0 ? 1 : 0
    }

    array(balanced(["<", ">"]), balanced(["<", "[", "]", ">"]), balanced(["<", "[", ">", "]"]), balanced(["[", "<"]), balanced([">"]), balanced([]), balanced(["[", "]", "<", ">", "[", "<", ">", "]"]))
  )", make_arr({num(1), num(1), num(0), num(0), num(0), num(1), num(1)}), compareValues);

  // 37. A literal with 200 elements over ten lines
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = [
      1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, 49, 52, 55, 58,
      61, 64, 67, 70, 73, 76, 79, 82, 85, 88, 91, 94, 97, 100, 103, 106, 109, 112, 115, 118,
      121, 124, 127, 130, 133, 136, 139, 142, 145, 148, 151, 154, 157, 160, 163, 166, 169, 172, 175, 178,
      181, 184, 187, 190, 193, 196, 199, 202, 205, 208, 211, 214, 217, 220, 223, 226, 229, 232, 235, 238,
      241, 244, 247, 250, 253, 256, 259, 262, 265, 268, 271, 274, 277, 280, 283, 286, 289, 292, 295, 298,
      301, 304, 307, 310, 313, 316, 319, 322, 325, 328, 331, 334, 337, 340, 343, 346, 349, 352, 355, 358,
      361, 364, 367, 370, 373, 376, 379, 382, 385, 388, 391, 394, 397, 400, 403, 406, 409, 412, 415, 418,
      421, 424, 427, 430, 433, 436, 439, 442, 445, 448, 451, 454, 457, 460, 463, 466, 469, 472, 475, 478,
      481, 484, 487, 490, 493, 496, 499, 502, 505, 508, 511, 514, 517, 520, 523, 526, 529, 532, 535, 538,
      541, 544, 547, 550, 553, 556, 559, 562, 565, 568, 571, 574, 577, 580, 583, 586, 589, 592, 595, 598
    ]

    decl s = 0
    decl i = 0

    while (i < r.size()) {
      s = s + r[i]
      i = i + 1
    }

    array(r.size(), s, r[0], r[199])
  )", make_arr({num(200), num(59900), num(1), num(598)}), compareValues);

  // 38. A literal with 2000 elements: a lot of values pushed before the array is built
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = [
      1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 43, 45, 47, 49,
      51, 53, 55, 57, 59, 61, 63, 65, 67, 69, 71, 73, 75, 77, 79, 81, 83, 85, 87, 89, 91, 93, 95, 97, 99,
      101, 103, 105, 107, 109, 111, 113, 115, 117, 119, 121, 123, 125, 127, 129, 131, 133, 135, 137, 139, 141, 143, 145, 147, 149,
      151, 153, 155, 157, 159, 161, 163, 165, 167, 169, 171, 173, 175, 177, 179, 181, 183, 185, 187, 189, 191, 193, 195, 197, 199,
      201, 203, 205, 207, 209, 211, 213, 215, 217, 219, 221, 223, 225, 227, 229, 231, 233, 235, 237, 239, 241, 243, 245, 247, 249,
      251, 253, 255, 257, 259, 261, 263, 265, 267, 269, 271, 273, 275, 277, 279, 281, 283, 285, 287, 289, 291, 293, 295, 297, 299,
      301, 303, 305, 307, 309, 311, 313, 315, 317, 319, 321, 323, 325, 327, 329, 331, 333, 335, 337, 339, 341, 343, 345, 347, 349,
      351, 353, 355, 357, 359, 361, 363, 365, 367, 369, 371, 373, 375, 377, 379, 381, 383, 385, 387, 389, 391, 393, 395, 397, 399,
      401, 403, 405, 407, 409, 411, 413, 415, 417, 419, 421, 423, 425, 427, 429, 431, 433, 435, 437, 439, 441, 443, 445, 447, 449,
      451, 453, 455, 457, 459, 461, 463, 465, 467, 469, 471, 473, 475, 477, 479, 481, 483, 485, 487, 489, 491, 493, 495, 497, 499,
      501, 503, 505, 507, 509, 511, 513, 515, 517, 519, 521, 523, 525, 527, 529, 531, 533, 535, 537, 539, 541, 543, 545, 547, 549,
      551, 553, 555, 557, 559, 561, 563, 565, 567, 569, 571, 573, 575, 577, 579, 581, 583, 585, 587, 589, 591, 593, 595, 597, 599,
      601, 603, 605, 607, 609, 611, 613, 615, 617, 619, 621, 623, 625, 627, 629, 631, 633, 635, 637, 639, 641, 643, 645, 647, 649,
      651, 653, 655, 657, 659, 661, 663, 665, 667, 669, 671, 673, 675, 677, 679, 681, 683, 685, 687, 689, 691, 693, 695, 697, 699,
      701, 703, 705, 707, 709, 711, 713, 715, 717, 719, 721, 723, 725, 727, 729, 731, 733, 735, 737, 739, 741, 743, 745, 747, 749,
      751, 753, 755, 757, 759, 761, 763, 765, 767, 769, 771, 773, 775, 777, 779, 781, 783, 785, 787, 789, 791, 793, 795, 797, 799,
      801, 803, 805, 807, 809, 811, 813, 815, 817, 819, 821, 823, 825, 827, 829, 831, 833, 835, 837, 839, 841, 843, 845, 847, 849,
      851, 853, 855, 857, 859, 861, 863, 865, 867, 869, 871, 873, 875, 877, 879, 881, 883, 885, 887, 889, 891, 893, 895, 897, 899,
      901, 903, 905, 907, 909, 911, 913, 915, 917, 919, 921, 923, 925, 927, 929, 931, 933, 935, 937, 939, 941, 943, 945, 947, 949,
      951, 953, 955, 957, 959, 961, 963, 965, 967, 969, 971, 973, 975, 977, 979, 981, 983, 985, 987, 989, 991, 993, 995, 997, 999,
      1001, 1003, 1005, 1007, 1009, 1011, 1013, 1015, 1017, 1019, 1021, 1023, 1025, 1027, 1029, 1031, 1033, 1035, 1037, 1039, 1041, 1043, 1045, 1047, 1049,
      1051, 1053, 1055, 1057, 1059, 1061, 1063, 1065, 1067, 1069, 1071, 1073, 1075, 1077, 1079, 1081, 1083, 1085, 1087, 1089, 1091, 1093, 1095, 1097, 1099,
      1101, 1103, 1105, 1107, 1109, 1111, 1113, 1115, 1117, 1119, 1121, 1123, 1125, 1127, 1129, 1131, 1133, 1135, 1137, 1139, 1141, 1143, 1145, 1147, 1149,
      1151, 1153, 1155, 1157, 1159, 1161, 1163, 1165, 1167, 1169, 1171, 1173, 1175, 1177, 1179, 1181, 1183, 1185, 1187, 1189, 1191, 1193, 1195, 1197, 1199,
      1201, 1203, 1205, 1207, 1209, 1211, 1213, 1215, 1217, 1219, 1221, 1223, 1225, 1227, 1229, 1231, 1233, 1235, 1237, 1239, 1241, 1243, 1245, 1247, 1249,
      1251, 1253, 1255, 1257, 1259, 1261, 1263, 1265, 1267, 1269, 1271, 1273, 1275, 1277, 1279, 1281, 1283, 1285, 1287, 1289, 1291, 1293, 1295, 1297, 1299,
      1301, 1303, 1305, 1307, 1309, 1311, 1313, 1315, 1317, 1319, 1321, 1323, 1325, 1327, 1329, 1331, 1333, 1335, 1337, 1339, 1341, 1343, 1345, 1347, 1349,
      1351, 1353, 1355, 1357, 1359, 1361, 1363, 1365, 1367, 1369, 1371, 1373, 1375, 1377, 1379, 1381, 1383, 1385, 1387, 1389, 1391, 1393, 1395, 1397, 1399,
      1401, 1403, 1405, 1407, 1409, 1411, 1413, 1415, 1417, 1419, 1421, 1423, 1425, 1427, 1429, 1431, 1433, 1435, 1437, 1439, 1441, 1443, 1445, 1447, 1449,
      1451, 1453, 1455, 1457, 1459, 1461, 1463, 1465, 1467, 1469, 1471, 1473, 1475, 1477, 1479, 1481, 1483, 1485, 1487, 1489, 1491, 1493, 1495, 1497, 1499,
      1501, 1503, 1505, 1507, 1509, 1511, 1513, 1515, 1517, 1519, 1521, 1523, 1525, 1527, 1529, 1531, 1533, 1535, 1537, 1539, 1541, 1543, 1545, 1547, 1549,
      1551, 1553, 1555, 1557, 1559, 1561, 1563, 1565, 1567, 1569, 1571, 1573, 1575, 1577, 1579, 1581, 1583, 1585, 1587, 1589, 1591, 1593, 1595, 1597, 1599,
      1601, 1603, 1605, 1607, 1609, 1611, 1613, 1615, 1617, 1619, 1621, 1623, 1625, 1627, 1629, 1631, 1633, 1635, 1637, 1639, 1641, 1643, 1645, 1647, 1649,
      1651, 1653, 1655, 1657, 1659, 1661, 1663, 1665, 1667, 1669, 1671, 1673, 1675, 1677, 1679, 1681, 1683, 1685, 1687, 1689, 1691, 1693, 1695, 1697, 1699,
      1701, 1703, 1705, 1707, 1709, 1711, 1713, 1715, 1717, 1719, 1721, 1723, 1725, 1727, 1729, 1731, 1733, 1735, 1737, 1739, 1741, 1743, 1745, 1747, 1749,
      1751, 1753, 1755, 1757, 1759, 1761, 1763, 1765, 1767, 1769, 1771, 1773, 1775, 1777, 1779, 1781, 1783, 1785, 1787, 1789, 1791, 1793, 1795, 1797, 1799,
      1801, 1803, 1805, 1807, 1809, 1811, 1813, 1815, 1817, 1819, 1821, 1823, 1825, 1827, 1829, 1831, 1833, 1835, 1837, 1839, 1841, 1843, 1845, 1847, 1849,
      1851, 1853, 1855, 1857, 1859, 1861, 1863, 1865, 1867, 1869, 1871, 1873, 1875, 1877, 1879, 1881, 1883, 1885, 1887, 1889, 1891, 1893, 1895, 1897, 1899,
      1901, 1903, 1905, 1907, 1909, 1911, 1913, 1915, 1917, 1919, 1921, 1923, 1925, 1927, 1929, 1931, 1933, 1935, 1937, 1939, 1941, 1943, 1945, 1947, 1949,
      1951, 1953, 1955, 1957, 1959, 1961, 1963, 1965, 1967, 1969, 1971, 1973, 1975, 1977, 1979, 1981, 1983, 1985, 1987, 1989, 1991, 1993, 1995, 1997, 1999,
      2001, 2003, 2005, 2007, 2009, 2011, 2013, 2015, 2017, 2019, 2021, 2023, 2025, 2027, 2029, 2031, 2033, 2035, 2037, 2039, 2041, 2043, 2045, 2047, 2049,
      2051, 2053, 2055, 2057, 2059, 2061, 2063, 2065, 2067, 2069, 2071, 2073, 2075, 2077, 2079, 2081, 2083, 2085, 2087, 2089, 2091, 2093, 2095, 2097, 2099,
      2101, 2103, 2105, 2107, 2109, 2111, 2113, 2115, 2117, 2119, 2121, 2123, 2125, 2127, 2129, 2131, 2133, 2135, 2137, 2139, 2141, 2143, 2145, 2147, 2149,
      2151, 2153, 2155, 2157, 2159, 2161, 2163, 2165, 2167, 2169, 2171, 2173, 2175, 2177, 2179, 2181, 2183, 2185, 2187, 2189, 2191, 2193, 2195, 2197, 2199,
      2201, 2203, 2205, 2207, 2209, 2211, 2213, 2215, 2217, 2219, 2221, 2223, 2225, 2227, 2229, 2231, 2233, 2235, 2237, 2239, 2241, 2243, 2245, 2247, 2249,
      2251, 2253, 2255, 2257, 2259, 2261, 2263, 2265, 2267, 2269, 2271, 2273, 2275, 2277, 2279, 2281, 2283, 2285, 2287, 2289, 2291, 2293, 2295, 2297, 2299,
      2301, 2303, 2305, 2307, 2309, 2311, 2313, 2315, 2317, 2319, 2321, 2323, 2325, 2327, 2329, 2331, 2333, 2335, 2337, 2339, 2341, 2343, 2345, 2347, 2349,
      2351, 2353, 2355, 2357, 2359, 2361, 2363, 2365, 2367, 2369, 2371, 2373, 2375, 2377, 2379, 2381, 2383, 2385, 2387, 2389, 2391, 2393, 2395, 2397, 2399,
      2401, 2403, 2405, 2407, 2409, 2411, 2413, 2415, 2417, 2419, 2421, 2423, 2425, 2427, 2429, 2431, 2433, 2435, 2437, 2439, 2441, 2443, 2445, 2447, 2449,
      2451, 2453, 2455, 2457, 2459, 2461, 2463, 2465, 2467, 2469, 2471, 2473, 2475, 2477, 2479, 2481, 2483, 2485, 2487, 2489, 2491, 2493, 2495, 2497, 2499,
      2501, 2503, 2505, 2507, 2509, 2511, 2513, 2515, 2517, 2519, 2521, 2523, 2525, 2527, 2529, 2531, 2533, 2535, 2537, 2539, 2541, 2543, 2545, 2547, 2549,
      2551, 2553, 2555, 2557, 2559, 2561, 2563, 2565, 2567, 2569, 2571, 2573, 2575, 2577, 2579, 2581, 2583, 2585, 2587, 2589, 2591, 2593, 2595, 2597, 2599,
      2601, 2603, 2605, 2607, 2609, 2611, 2613, 2615, 2617, 2619, 2621, 2623, 2625, 2627, 2629, 2631, 2633, 2635, 2637, 2639, 2641, 2643, 2645, 2647, 2649,
      2651, 2653, 2655, 2657, 2659, 2661, 2663, 2665, 2667, 2669, 2671, 2673, 2675, 2677, 2679, 2681, 2683, 2685, 2687, 2689, 2691, 2693, 2695, 2697, 2699,
      2701, 2703, 2705, 2707, 2709, 2711, 2713, 2715, 2717, 2719, 2721, 2723, 2725, 2727, 2729, 2731, 2733, 2735, 2737, 2739, 2741, 2743, 2745, 2747, 2749,
      2751, 2753, 2755, 2757, 2759, 2761, 2763, 2765, 2767, 2769, 2771, 2773, 2775, 2777, 2779, 2781, 2783, 2785, 2787, 2789, 2791, 2793, 2795, 2797, 2799,
      2801, 2803, 2805, 2807, 2809, 2811, 2813, 2815, 2817, 2819, 2821, 2823, 2825, 2827, 2829, 2831, 2833, 2835, 2837, 2839, 2841, 2843, 2845, 2847, 2849,
      2851, 2853, 2855, 2857, 2859, 2861, 2863, 2865, 2867, 2869, 2871, 2873, 2875, 2877, 2879, 2881, 2883, 2885, 2887, 2889, 2891, 2893, 2895, 2897, 2899,
      2901, 2903, 2905, 2907, 2909, 2911, 2913, 2915, 2917, 2919, 2921, 2923, 2925, 2927, 2929, 2931, 2933, 2935, 2937, 2939, 2941, 2943, 2945, 2947, 2949,
      2951, 2953, 2955, 2957, 2959, 2961, 2963, 2965, 2967, 2969, 2971, 2973, 2975, 2977, 2979, 2981, 2983, 2985, 2987, 2989, 2991, 2993, 2995, 2997, 2999,
      3001, 3003, 3005, 3007, 3009, 3011, 3013, 3015, 3017, 3019, 3021, 3023, 3025, 3027, 3029, 3031, 3033, 3035, 3037, 3039, 3041, 3043, 3045, 3047, 3049,
      3051, 3053, 3055, 3057, 3059, 3061, 3063, 3065, 3067, 3069, 3071, 3073, 3075, 3077, 3079, 3081, 3083, 3085, 3087, 3089, 3091, 3093, 3095, 3097, 3099,
      3101, 3103, 3105, 3107, 3109, 3111, 3113, 3115, 3117, 3119, 3121, 3123, 3125, 3127, 3129, 3131, 3133, 3135, 3137, 3139, 3141, 3143, 3145, 3147, 3149,
      3151, 3153, 3155, 3157, 3159, 3161, 3163, 3165, 3167, 3169, 3171, 3173, 3175, 3177, 3179, 3181, 3183, 3185, 3187, 3189, 3191, 3193, 3195, 3197, 3199,
      3201, 3203, 3205, 3207, 3209, 3211, 3213, 3215, 3217, 3219, 3221, 3223, 3225, 3227, 3229, 3231, 3233, 3235, 3237, 3239, 3241, 3243, 3245, 3247, 3249,
      3251, 3253, 3255, 3257, 3259, 3261, 3263, 3265, 3267, 3269, 3271, 3273, 3275, 3277, 3279, 3281, 3283, 3285, 3287, 3289, 3291, 3293, 3295, 3297, 3299,
      3301, 3303, 3305, 3307, 3309, 3311, 3313, 3315, 3317, 3319, 3321, 3323, 3325, 3327, 3329, 3331, 3333, 3335, 3337, 3339, 3341, 3343, 3345, 3347, 3349,
      3351, 3353, 3355, 3357, 3359, 3361, 3363, 3365, 3367, 3369, 3371, 3373, 3375, 3377, 3379, 3381, 3383, 3385, 3387, 3389, 3391, 3393, 3395, 3397, 3399,
      3401, 3403, 3405, 3407, 3409, 3411, 3413, 3415, 3417, 3419, 3421, 3423, 3425, 3427, 3429, 3431, 3433, 3435, 3437, 3439, 3441, 3443, 3445, 3447, 3449,
      3451, 3453, 3455, 3457, 3459, 3461, 3463, 3465, 3467, 3469, 3471, 3473, 3475, 3477, 3479, 3481, 3483, 3485, 3487, 3489, 3491, 3493, 3495, 3497, 3499,
      3501, 3503, 3505, 3507, 3509, 3511, 3513, 3515, 3517, 3519, 3521, 3523, 3525, 3527, 3529, 3531, 3533, 3535, 3537, 3539, 3541, 3543, 3545, 3547, 3549,
      3551, 3553, 3555, 3557, 3559, 3561, 3563, 3565, 3567, 3569, 3571, 3573, 3575, 3577, 3579, 3581, 3583, 3585, 3587, 3589, 3591, 3593, 3595, 3597, 3599,
      3601, 3603, 3605, 3607, 3609, 3611, 3613, 3615, 3617, 3619, 3621, 3623, 3625, 3627, 3629, 3631, 3633, 3635, 3637, 3639, 3641, 3643, 3645, 3647, 3649,
      3651, 3653, 3655, 3657, 3659, 3661, 3663, 3665, 3667, 3669, 3671, 3673, 3675, 3677, 3679, 3681, 3683, 3685, 3687, 3689, 3691, 3693, 3695, 3697, 3699,
      3701, 3703, 3705, 3707, 3709, 3711, 3713, 3715, 3717, 3719, 3721, 3723, 3725, 3727, 3729, 3731, 3733, 3735, 3737, 3739, 3741, 3743, 3745, 3747, 3749,
      3751, 3753, 3755, 3757, 3759, 3761, 3763, 3765, 3767, 3769, 3771, 3773, 3775, 3777, 3779, 3781, 3783, 3785, 3787, 3789, 3791, 3793, 3795, 3797, 3799,
      3801, 3803, 3805, 3807, 3809, 3811, 3813, 3815, 3817, 3819, 3821, 3823, 3825, 3827, 3829, 3831, 3833, 3835, 3837, 3839, 3841, 3843, 3845, 3847, 3849,
      3851, 3853, 3855, 3857, 3859, 3861, 3863, 3865, 3867, 3869, 3871, 3873, 3875, 3877, 3879, 3881, 3883, 3885, 3887, 3889, 3891, 3893, 3895, 3897, 3899,
      3901, 3903, 3905, 3907, 3909, 3911, 3913, 3915, 3917, 3919, 3921, 3923, 3925, 3927, 3929, 3931, 3933, 3935, 3937, 3939, 3941, 3943, 3945, 3947, 3949,
      3951, 3953, 3955, 3957, 3959, 3961, 3963, 3965, 3967, 3969, 3971, 3973, 3975, 3977, 3979, 3981, 3983, 3985, 3987, 3989, 3991, 3993, 3995, 3997, 3999
    ]

    array(r.size(), r[0], r[999], r[1999])
  )", make_arr({num(2000), num(1), num(1999), num(3999)}), compareValues);

  // 39. A literal nested 30 levels deep, walked down with a loop (a[0] thirty times)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = [[[[[[[[[[[[[[[[[[[[[[[[[[[[[[7]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]
    decl i = 0

    while (i < 30) {
      a = a[0]
      i = i + 1
    }

    a
  )", makeNumber(7), compareValues);


  }

  }
