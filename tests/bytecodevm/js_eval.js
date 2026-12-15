function array(...args) {
  console.log(args)
} 


    let a = [0, 0]
    let b = [0, 0]

    a[0] = b[1] = 5

    array(a[0], b[1])
