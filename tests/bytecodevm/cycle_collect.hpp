
  // The unit tests for self referencing are non-standard since all the memory will always be cleaned up by the Cycle Collector
  // So it is unacceptable to keep it on for the standard reference counting (unit tests).
  TEST_BLOCK("Self Referencing | Memory Leak Problem") {

  // However, generally speaking, self referencing objects is considered a bad (programming) practice.
  // But is is a good practice at the same time for various use cases.
  // There are tradeoffs in Decl: for example, because there is no (periodic or of the like) cycle collector in Decl for the time being, the self-reference (circular) objects are just gonna keep hanging until the program exists and clears them all up.
  // However, this has been resolved by introducing CustomMemoryManagement::CycleCollectGuard. This feature is enabled manually and is turned off by default while Decl is in active development.
  // The huge downside of this implemention is the fact that your circular references will be alive through the entirety of the program - no matter the scope or frame. They will be cleaned up only after the entire program exists safely.


  // Self-Referencing | Cycle Collector
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    arr.push(arr)
    arr.push(arr)
    arr.push(arr)

    arr.push(namespace())

  )", makeNull(), [](const Value&, const Value&) { return true; });

  // 31. A literal that contains itself
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl a = [1]
    a.push(a)

    array(a[1][1][0], a.size(), a[1].size())
  )", make_arr({num(1), num(2), num(2)}), compareValues);

  // Self-Referencing | Cycle Collector?
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl n = namespace()

    n.nn = n

  )", makeNull(), [](const Value&, const Value&) { return true; });

  // Function Bind stored in nested structure and called
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    arr.push(namespace())

    arr[0].fn = arr.push


  )", makeNull(), [](const Value&, const Value&) { return true; });

  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    decl n = namespace()

    decl _bind = arr.push
    n.fn = arr.push

    n.fn(1)

    arr
  )", make_arr({num(1)}), compareValues);

  // Array + Namespace cross-referencing one another
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    decl n = namespace()


    arr[0] = n; // n: c: 2

    n.arr = arr // arr: c: 2

    n.n = n // n: c: 3


  )", makeNull(), [](const Value&, const Value&) { return true; });

TEST_BLOCK("Cross References | No Collector") {

  // dense mesh: 50 namespaces, each with a self reference, links to two others,
  // a reference to the array that holds it, a reference to a shared hash table that
  // holds it, a bound method pointing back at its own link array, and a string.
  // The table also contains itself and the array.
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl nodes = array()
    decl index = hash_table()
    decl i = 0

    while (i < 50) {
      decl n = namespace()
      n.id = i
      n.me = n
      n.links = array()
      n.all = nodes
      n.index = index
      n.tag = "node" + "-" + "x"
      n.push_link = n.links.push

      nodes.push(n)
      index[i] = n
      i = i + 1
    }

    i = 0

    while (i < 50) {
      decl n = nodes[i]

      decl j = i + 1
      if (j == 50) {
        j = 0
      }
      n.push_link(nodes[j])

      j = i + 3
      if (j >= 50) {
        j = j - 50
      }
      n.push_link(nodes[j])

      i = i + 1
    }

    index["nodes"] = nodes
    index["self"] = index

    array(
      nodes[0].links[0].links[1].id,
      index[49].links[0].id,
      nodes[48].links[1].links[1].id,
      nodes[10].all[20].index[30].me.id,
      index["self"]["nodes"][7].tag
    )
  )", make_arr({num(4), num(0), num(4), num(30), make_str("node-x")}), compareValues);

}

TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  func make() {
    decl t = hash_table()

    t["k" + "1"] = t
    t["k" + "2"] = array(t)
    t["k" + "3"] = "v" + "al"

    return 0
  }

  make()
  make()

  7
)", makeNumber(7), compareValues);

  // 22. a table that contains itself (collector test)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 1}

    t[2] = t

    t[2][2][2][1]
  )", makeNumber(1), compareValues);

// Circular-Reference Stress (Heavy) tests OK
// With the the objected nested 20000+, and 200000+ deep, we are facing heap and stack overflows since the destructors (~Value()) are invoked recurively based on the nested values (RAII clean up) problem.
// This issue was fixed for circular references with DeclAlloc (and with containers_blocks and blocks) but not for these ...
// Not sure how we handle that - for now.
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl head = namespace()
  decl cur = head
  decl i = 0

  while (i < 2000) {
    decl n = namespace()
    cur.next = n
    cur = n
    i = i + 1
  }

  head.n1 = head // Detach the ref count with self-reference so that the cycle collect is tested with no stack overflow.

  head = 0
  cur = 0

  7
)", makeNumber(7), compareValues);

// the same with nested arrays, 200,000 levels deep
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl a = array()
  decl i = 0

  while (i < 2000) {
    a = array(a)
    i = i + 1
  }

  a.push(a) // Detach the ref count with self-reference so that the cycle collect is tested with no stack overflow.

  a = 0

  7
)", makeNumber(7), compareValues);


/*
// RAII Stress (Heavy) tests OK
// With the the objected nested 20000+, and 200000+ deep, we are facing heap and stack overflows since the destructors (~Value()) are invoked recurively based on the nested values (RAII clean up) problem.
// This issue was fixed for circular references with DeclAlloc (and with containers_blocks and blocks) but not for these ...
// Not sure how we handle that - for now.
// Suggested workaround for the time being:
// ulimit -s 65536 // 65mbs or more
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl head = namespace()
  decl cur = head
  decl i = 0

  while (i < 20000) {
    decl n = namespace()
    cur.next = n
    cur = n
    i = i + 1
  }

  head = 0
  cur = 0

  7
)", makeNumber(7), compareValues);

// the same with nested arrays, 200,000 levels deep
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl a = array()
  decl i = 0

  while (i < 20000) {
    a = array(a)
    i = i + 1
  }

  a = 0

  7
)", makeNumber(7), compareValues);
*/

TEST_BLOCK("Lambdas | Circular") {

  /*
  // NOTE: Won't work due to the decl keyword declaring from right to left
  // Lambda Capturing itself and calling recursion
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(



    decl factorial = lambda (n) {
      return (n <= 1) ? 1 : n * factorial(n - 1);
    }

    factorial(5)
  )", makeNumber(120), compareValues);
  */

  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    arr[0] = lambda (n) {
      return (n <= 1) ? 1 : n * arr[0](n - 1);
    }

    decl factorial = arr[0]

    factorial(5)
  )", makeNumber(120), compareValues);

  // A reference cycle through a lambda: o -> lambda -> o (collector test)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl o = array()

    o.push(lambda() {
      return o
    })

    1
  )", makeNumber(1), compareValues);

  // The cycle is real: the lambda hands back the array that holds it
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl o = array(10)

    o.push(lambda() {
      return o
    })

    o[1]()[0]
  )", makeNumber(10), compareValues);

  // 2. the lambda reaches itself through a captured array holder
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 2) {
        return n
      }
      return h[0](n - 1) + h[0](n - 2)
    }

    decl fib = h[0]

    array(fib(0), fib(1), fib(2), fib(10), h[0](12))
  )", make_arr({num(0), num(1), num(1), num(55), num(144)}), compareValues);


  // 3. mutual recursion through a shared holder
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0, 0)

    h[0] = lambda(n) {
      if (n < 1) {
        return 1
      }
      return h[1](n - 1)
    }

    h[1] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return h[0](n - 1)
    }

    array(h[0](0), h[0](1), h[0](10), h[0](7), h[1](7))
  )", make_arr({num(1), num(0), num(1), num(0), num(1)}), compareValues);


  // 4. a recursive lambda that returns nothing and fills an outer array
  // The Edge Case that a lambda loads the captured variable in order
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl out = array()
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 5) {
        out.push(n)
        h[0](n + 1)
      }
    }


    decl r = h[0](0)

    array(r, out)
  )", make_arr({makeNull(), make_arr({num(0), num(1), num(2), num(3), num(4)})}), compareValues);


  // 5. recursion with the work done after the call returns
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl out = array()
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 4) {
        h[0](n + 1)
        out.push(n)
      }
    }

    h[0](0)
    out
  )", make_arr({num(3), num(2), num(1), num(0)}), compareValues);


  // 6. a throw several frames deep unwinds all of them
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n == 3) {
        throw n
      }
      return h[0](n + 1)
    }

    decl r = 0

    try {
      r = h[0](0)
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(3), compareValues);


  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(

func create_class(i) {
  decl _class = namespace()

  _class.i = i
  _class.str = "AAAAAA" // make sure the string is cleand up in the circular structure
  
  _class.set_i = lambda(i) {
    _class.i = i
  }

  _class.get_i = lambda() {
    return _class.i
  }
  
  return _class
}


decl my_instance = create_class(2)

decl n = my_instance.get_i()

my_instance.set_i(10)

array(n, my_instance.get_i())
  )", make_arr({ num(2), num(10) }), compareValues);


  // 7. the same lambda is usable again after a throw went through it
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n == 3) {
        throw n
      }
      if (n > 3) {
        return n
      }
      return h[0](n + 1)
    }

    decl r = array()

    try {
      h[0](0)
    } catch (e) {
      r.push(e)
    }

    r.push(h[0](4))
    r.push(h[0](10))
    r
  )", make_arr({num(3), num(4), num(10)}), compareValues);


  // 8. each factory call builds its own recursive lambda (a real cycle: holder -> lambda -> holder)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    func make(k) {
      decl h = array(0)
      h[0] = lambda(n) {
        if (n < 1) {
          return k
        }
        return n + h[0](n - 1)
      }
      return h[0]
    }

    decl a = make(0)
    decl b = make(100)

    array(a(3), b(3), a(4), b(0))
  )", make_arr({num(6), num(106), num(10), num(100)}), compareValues);



  // 9. many recursive lambdas created and dropped (collector, no leaks)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    func make(k) {
      decl h = array(0)
      h[0] = lambda(n) {
        if (n < 1) {
          return k
        }
        return h[0](n - 1)
      }
      return h[0]
    }

    decl total = 0
    decl i = 0

    while (i < 200) {
      decl f = make(i)
      total = total + f(5)
      i = i + 1
    }

    total
  )", makeNumber(19900), compareValues);



  // 11. deeper recursion (raise or lower this to match your frame limit)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return n + h[0](n - 1)
    }

    h[0](1000)
  )", makeNumber(500500), compareValues);

  // 20. a throw 50 frames deep, then the same lambda still works
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        throw "bottom"
      }
      return h[0](n - 1) + 1
    }

    decl r = array()

    try {
      h[0](50)
    } catch (e) {
      r.push(e)
    }

    try {
      h[0](3)
    } catch (e) {
      r.push(e)
    }

    h[0] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return h[0](n - 1) + 1
    }

    r.push(h[0](50))
    r
  )", make_arr({make_str("bottom"), make_str("bottom"), num(50)}), compareValues);


  // 21. a try at every level of a recursion, each one rethrowing e + 1
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        throw 0
      }
      try {
        h[0](n - 1)
      } catch (e) {
        throw e + 1
      }
    }

    decl r = 0

    try {
      h[0](20)
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(20), compareValues);

  // 15. Mutual recursion between two lambdas held in one captured array, a thousand levels deep
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    func parity(n) {
      decl h = array(0, 0)

      h[0] = lambda(k) {
        if (k < 1) {
          return 1
        }
        return h[1](k - 1)
      }

      h[1] = lambda(k) {
        if (k < 1) {
          return 0
        }
        return h[0](k - 1)
      }

      return h[0](n)
    }

    array(parity(0), parity(1), parity(10), parity(101), parity(1000))
  )", make_arr({num(1), num(0), num(1), num(0), num(1)}), compareValues);


  // 28. A reference cycle through a lambda (o holds a lambda that returns o), walked several times
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    func cyc() {
      decl o = array()

      o.push(lambda() { return o })
      o.push(7)

      return o
    }

    decl o = cyc()

    array(o[0]()[1], o[0]()[0]()[1], o[0]()[0]()[0]()[1], o.size())
  )", make_arr({num(7), num(7), num(7), num(2)}), compareValues);

  }

}