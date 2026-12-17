
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    decl arr = array(0)

    decl arr1 = array(0)

    arr[0] = arr1

    decl b = 1
    decl c = 1;

    (b && c) && (((b = arr)[0])[0] = 33)



    arr[0]
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

const namespace = () => ({})

console.log(source);

console.log(eval(source));
