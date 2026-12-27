
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        throw 0
      }
      try {
        h[0](n - 1)
      } catch (e) {
        throw e + 1
      }
    }

    decl r = 0

    try {
      h[0](20)
    } catch (e) {
      r = e
    }

    r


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
