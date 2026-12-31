
// Entire Decl Programs

TEST_BLOCK("Decl Programs") {


  TEST_BLOCK("Lambda Yield Generator") {

    // Replicating yield using lambdas
    // and creating our own generator
    TEST_DECL_PROGRAM_AND_COMPARE(R"(

func generator() {

  // Or use namespace, preferbly
  decl state_vars = {
    "i": 0,
  }

  // Snapshot of variables used within the lambda: Saving/Capturing the state_vars with lambda
  decl yield_iterate = lambda() {

    while(state_vars["i"] < 10) {

      decl tmp = state_vars["i"]

      state_vars["i"] = state_vars["i"] + 1

      // Essentially, yield
      return { "value": tmp, "done": false }
    }

    // Essentially, yield done
    return { "value": null, "done": true }

  }


  return yield_iterate
}

decl gen = generator()


decl next = gen()

decl arr = array()

while(next["done"] != true) {

  arr.push(next["value"])

  next = gen()
}

arr

    )", make_arr({ num(0), num(1), num(2), num(3), num(4), num(5), num(6), num(7), num(8), num(9) }), compareValues);

    // Using namespace alternative/variant
    TEST_DECL_PROGRAM_AND_COMPARE(R"(

func generator() {

  // Or use namespace, preferbly
  decl state_vars = namespace()

  state_vars.i = 0

  // Snapshot of variables used within the lambda: Saving/Capturing the state_vars with lambda
  decl yield_iterate = lambda() {

    while(state_vars.i < 10) {

      decl tmp = state_vars.i

      state_vars.i = state_vars.i + 1

      // Essentially, yield
      return { "value": tmp, "done": false }
    }

    // Essentially, yield done
    return { "value": null, "done": true }

  }


  return yield_iterate
}

decl gen = generator()


decl next = gen()

decl arr = array()

while(next["done"] != true) {

  arr.push(next["value"])

  next = gen()
}

arr

    )", make_arr({ num(0), num(1), num(2), num(3), num(4), num(5), num(6), num(7), num(8), num(9) }), compareValues);


  }


}
