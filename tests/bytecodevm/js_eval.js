
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    func f(a, b, c) { return array(a, b, c) }
    decl arr = array(10, 20, 30)

    f(1, 0 || arr[1 && 2], 3 && 4)
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

console.log(source);
console.log(eval(source));
