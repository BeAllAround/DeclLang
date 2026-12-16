
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `
    decl log = array()
    decl a = array(0)
    decl b = array(0)

    func pick(arr, tag) {
      log.push(tag)
      return arr
    }

    pick(a, 1)[0] = pick(b, 2)[0] = 5

    array(log[0], log[1], a[0], b[0])
`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => items;

console.log(source);
console.log(eval(source));
