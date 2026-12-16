function array(...args) {
  console.log(args)

  return [...args]
} 


    let arr = array(10, 20)
    let i = 0

    arr[i = 0] = arr[i = 1]

    array(arr[0], arr[1], i)
