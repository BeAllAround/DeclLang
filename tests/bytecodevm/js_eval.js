
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
  func boom() { throw 1 }
  func add(a, b) { return a + b }

  decl alive = 0
  decl i = 0
  decl sum = 0

  while (i < 100) {
    i = i + 1
    alive = 10
    try {
      array(1, 2, add(3, 4 + boom()))
    } catch(e) {
      sum = sum + e
    }
  }
  array(alive, sum)
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

console.log(source);
console.log(eval(source));
