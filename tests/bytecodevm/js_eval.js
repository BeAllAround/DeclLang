
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `

    func boom() { throw 9 }

    decl r = 0

    try {
      array(1, 2, !boom())
    } catch(e) {
      r = e
    }

    r

`;



source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

const array = (...items) => {
  Object.defineProperty(items, "push", {
    value: (...v) => Array.prototype.push.apply(items, v)
  });
  return items;
};

const namespace = () => ({})

const hash_table = () => ({})

console.log(source);

console.log(eval(source));
