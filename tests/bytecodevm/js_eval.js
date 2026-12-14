function array(...args) {
  console.log(args)
} 

let x = 0
    let y = 0
    let z = 0
    let thrown = 0

    try {
      while (x < 4) {
        x = x + 1
        y = 0
        while (y < 4) {
          y = y + 1
          z = z + 1
          if (x == 2 && y == 2) {
            throw 99
          }
        }
      }
    } catch(e) {
      thrown = e
    }

    array(x, y, z, thrown)
