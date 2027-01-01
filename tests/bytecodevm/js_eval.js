
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    func chain() {
      decl v0 = 1

      return lambda() {
        decl v1 = 2

        return lambda() {
          decl v2 = 5

          return lambda() {
            decl v3 = 10

            return lambda() {
              decl v4 = 17

              return lambda() {
                decl v5 = 26

                return lambda() {
                  decl v6 = 37

                  return lambda() {
                    decl v7 = 50

                    return lambda() {
                      decl v8 = 65

                      return lambda() {
                        decl v9 = 82

                        return lambda() {
                          decl v10 = 101

                          return lambda() {
                            decl v11 = 122

                            return lambda() {
                              decl v12 = 145

                              return lambda() {
                                decl v13 = 170

                                return lambda() {
                                  decl v14 = 197

                                  return lambda() {
                                    decl v15 = 226

                                    return lambda() {
                                      decl v16 = 257

                                      return lambda() {
                                        decl v17 = 290

                                        return lambda() {
                                          decl v18 = 325

                                          return lambda() {
                                            decl v19 = 362

                                            return lambda() {
                                              decl v20 = 401

                                              return lambda() {
                                                decl v21 = 442

                                                return lambda() {
                                                  decl v22 = 485

                                                  return lambda() {
                                                    decl v23 = 530

                                                    return lambda() {
                                                      decl v24 = 577

                                                      return lambda() {
                                                        decl v25 = 626

                                                        return lambda() {
                                                          decl v26 = 677

                                                          return lambda() {
                                                            decl v27 = 730

                                                            return lambda() {
                                                              decl v28 = 785

                                                              return lambda() {
                                                                decl v29 = 842

                                                                return lambda() {
                                                                  decl v30 = 901

                                                                  return lambda() {
                                                                    decl v31 = 962

                                                                    return lambda() {
                                                                      decl v32 = 1025

                                                                      return lambda() {
                                                                        decl v33 = 1090

                                                                        return lambda() {
                                                                          decl v34 = 1157

                                                                          return lambda() {
                                                                            decl v35 = 1226

                                                                            return lambda() {
                                                                              decl v36 = 1297

                                                                              return lambda() {
                                                                                decl v37 = 1370

                                                                                return lambda() {
                                                                                  decl v38 = 1445

                                                                                  return lambda() {
                                                                                    decl v39 = 1522

                                                                                    return lambda() {
                                                                                      decl v40 = 1601

                                                                                      return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20 + v21 + v22 + v23 + v24 + v25 + v26 + v27 + v28 + v29 + v30 + v31 + v32 + v33 + v34 + v35 + v36 + v37 + v38 + v39 + v40
                                                                                    }
                                                                                  }
                                                                                }
                                                                              }
                                                                            }
                                                                          }
                                                                        }
                                                                      }
                                                                    }
                                                                  }
                                                                }
                                                              }
                                                            }
                                                          }
                                                        }
                                                      }
                                                    }
                                                  }
                                                }
                                              }
                                            }
                                          }
                                        }
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }

    chain()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()()


`;




source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");
source = source.replace(/\blambda\b/gi, "function");

Array.prototype.size = function() {
  return this.length
}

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
