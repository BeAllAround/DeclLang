
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `

    decl add_to = lambda(base) {
      return lambda(n) {
        if (n < 1) {
          return base
        }
        return n + add_to(base)(n - 1)
      }
    }

    decl f = add_to(100)
    decl g = add_to(0)

    array(f(0), f(3), g(3))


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
