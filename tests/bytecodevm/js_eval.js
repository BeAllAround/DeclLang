
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    decl n = 1000

    func f(n) {
      return n * 2
    }

    func g() {
      return n
    }

    array(f(3), g(), f(g()))

`;




source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");
source = source.replace(/\blambda\b/gi, "function");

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
