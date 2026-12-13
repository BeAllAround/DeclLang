function array(...args) {
  console.log(args)
} 


  let x = 0;
  let y = 0;

  while (x < 3) {
    x = x + 1;
    while (1) {
      y = y + 1;
      break
    }
  }

  array(x, y)

