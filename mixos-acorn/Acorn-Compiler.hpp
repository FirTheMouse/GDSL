#pragma once
#include "../mixos-acorn/Acorn-Blackfeather.hpp"
#include <charconv>

#define LOBOTOMIZE_M_STAGE 1

namespace Acorn {
    struct Compiler_Unit : public virtual Blackfeather_Unit {


        Compiler_Unit(uint16_t _uid) : Unit(_uid)  { init(); }
        Compiler_Unit() {init();}

        uint32_t setup_unit_data() {
            uint32_t id = types.add_idx();
            std::string s = "unitdata";
            types[id].label = s;
            types.addcell(id,s.data(),s.length(),string_id);
            return id;
        }

        uint32_t unitdata_col = setup_unit_data();
        uint32_t global_value_table_idx = note_value(types[unitdata_col], "global_values", sizeof(Ptr), value_id);
        uint32_t global_node_table_idx = note_value(types[unitdata_col], "global_nodes", sizeof(Ptr), node_id);
        
        Ptr global_left_binding_powers_ptr = add_ticket(&types,"left_binding_powers",unitdata_col,4,int_id);
        Ptr global_right_binding_powers_ptr = add_ticket(&types,"right_binding_powers",unitdata_col,4,int_id);
        
        Stage& walk_handlers = reg_stage("walking"); 

        Stage& a_handlers = reg_stage("assembling");
        Stage& s_handlers = reg_stage("scoping");
        Stage& t_handlers = reg_stage("typing");
    
        Stage& d_handlers = reg_stage("discovering");
        Stage& r_handlers = reg_stage("resolving");
        Stage& e_handlers = reg_stage("evaluating");
    
        Stage& m_handlers = reg_stage("modeling");
        Stage& i_handlers = reg_stage("interpreting");
        Stage& x_handlers = reg_stage("executing");

        Stage& recompiling_handlers = reg_stage("recompiling"); 


        Stage& help_handlers = reg_stage("helping"); 
        map<std::string,std::string> help_messages;
        bool help_modifies_source = false;
        bool help_prints = true;
        void resolve_help_message(Context& ctx, const std::string& msg){
            if(help_prints) {print(msg);}
            if(help_modifies_source){ctx.source() = msg;}
        }
        bool add_help_handler(uint32_t id, Handler help_handler) {
            help_handlers[id] = help_handler;
            return true;
        }
        bool add_help_message(const std::string& key, const std::string& msg) {
            help_messages[key] = msg;
            return true;
        }

        map<uint32_t,bool> intentional_unary;

        //For my sanity
        string resolve_string_ticket(Node n) {
            if(is_live(n.value())) {
                if(is_live(n.value().data_ptr())&&!n.value().data_col().empty()&&is_live(n.getPtr())) {
                    return n.getString();
                } else {
                    Ptr p = get_ticket(n,getOrPutPool(resolve_to_subunit(n),"Names"),char_id);
                    CHECK_ERROR_VAL(deadptr,"Bad ticket in resolve_string_ticket");
                    n.value().set((void*)&p);
                    return (string&)p;
                }
            }
            return deadptr;
        }

        Ptr resolve_ticket(Node n,  uint32_t size, uint32_t type, Ptr in = deadptr) {
            if(is_live(n.value())) {
                if(is_live(n.value().data_ptr())&&!n.value().data_col().empty()&&is_live(n.getPtr())) {
                    return n.getPtr();
                } else {
                    Ptr p = deadptr;
                    if(is_live(in)){
                        p = get_ticket(in,size,type);
                    } else {
                        p = Acorn::get_ticket(n,getOrPutPool(resolve_to_subunit(n),"Names"),size,type);
                    } 
                    CHECK_ERROR_VAL(deadptr,"Failed while creating new ticket for resolve ticket");
                    n.value().set((void*)&p);
                    return p;
                }
            }
            return deadptr;
        }

        map<std::string,uint32_t> keywords;
        map<uint32_t,Value> associated_values; 
        map<uint32_t,bool> qual_lookup; //true = typed qual, false = untyped qual
        map<uint32_t,bool> is_true_type;

        void a_pass_resolve_keywords(node_col nodes, int context = -1) {
            // for(int i=0;i<nodes.length();i++) {
            //     Node node = nodes[i];
            //     //log("Keyword resolving ",node_info(node));
            //     if(keywords.hasKey(node.name().to_std())) {
            //         for(type_and_value& tnv : keywords.getAll(node.name().to_std())) {
            //             Value v = tnv.value;
            //             if(is_live(v)) {
            //                 if(v.reg()==-1||v.reg()==context) { //By default is -1
            //                     if(is_owning(v)) {
            //                         node.value(make_root_value(node)); //Make a value to copy into
            //                         node.value().copy(v,true);
            //                         node.value().reg(-1); //Reset to -1 for cleanliness
            //                     } else {
            //                         node.value(v);
            //                     }
            //                 }
            //             }
            //         }
            //     }

            //     if(is_live(node.value())) {
            //         context =  node.value().sub_type();
            //     }

            //     a_pass_resolve_keywords(node.children(), context);

            //     //No scopes! To work with precompiling passes and also because there shouldn't be any scopes in a stage
            //     // for(int s = 0;s<node.scopes().length();s++) {
            //     //     a_pass_resolve_keywords(node.scopes()[s].children(), context);
            //     // }
            // }
        };


        void add_type_stamping_handler(uint32_t type) {
            is_true_type[type] = true;
            //[CHECK: general things here as well, compare against 0.7.5 backup for regressions]
            // t_handlers[to_prefix_id(type)] = [this](Context& ctx){
            //     if(ctx.node().type()==identifier_id) {
            //         ctx.value().type(ctx.qual().type());
            //         ctx.value().size(size_of(ctx.qual().type()));
            //     }
            // };
            // x_handlers[type] = [this](Context& ctx){ //For casting
            //     standard_sub_process(ctx);
            //     if(!ctx.node().children().empty()) {
            //         ctx.node().value().copy(ctx.node().children()[0].value(),false);
            //         ctx.node().value().type(ctx.node().type());
            //     }
            // };
        }
        void register_type_initilizers(uint32_t prefix_type) {
            r_handlers[prefix_type] = [this](Context& ctx){
                if(ctx.value().size()==0&&layouts.hasKey(ctx.value().type())) {
                    ctx.value().size(layouts.get(ctx.value().type()).total_size);
                }
            };
            //v this is probably what was causing problems with query, very suspect, investigate later!
            // x_handlers[prefix_type] = [this](Context& ctx){
            //     if(is_live(ctx.value())&&ctx.value().quals()[0].type()!=ptr_id) { //Beause Ptrs store subtypes in their quals
            //         ctx.value().data_col().push_default();
            //         ctx.value().data_col().heterogenous = true;
            //     }
            // }; 
            //[CHECK: if these should even be here in the first place. The above should probably be using is first type qual and checking if it exists in layout if it should be a handler at all!]
        }

        Value make_type_value(const std::string& f, size_t size = 0) {
            uint32_t id = reg_id(f);
            uint32_t prefix_id = reg_id("prefix_"+f);
            uint32_t suffix_id = reg_id("suffix_"+f);
            Value val = make_global_value();
            val.type(id); val.size(size);
            add_type_stamping_handler(val.type());
            return  val;
        }

        uint32_t make_type(const std::string& f, uint32_t size = 0, Handler value_print = nullptr) {
            Value val = make_type_value(f,size);
            keywords.put(f,val.type());
            associated_values.put(val.type(),val);
            register_type_initilizers(to_prefix_id(val.type()));
            if(value_print) {
                value_printers[val.type()] = value_print;
            }
            qual_lookup.put(val.type(),true);
            return val.type();
        }

        void register_type(const std::string& label, uint32_t type, uint32_t size) {
            Value val = make_global_value(); val.type(type); val.size(size);
            add_type_stamping_handler(type);
            keywords.put(label,type);
            associated_values.put(type,val);
            qual_lookup.put(type,true);
        }

        uint32_t register_qual_ids(const std::string& f) {
            uint32_t id = reg_id(f);
            uint32_t prefix_id = reg_id("prefix_"+f);
            uint32_t suffix_id = reg_id("suffix_"+f);
            return id;
        }

        uint32_t add_qual(const std::string& f, uint32_t size = 0) {
            uint32_t id = register_qual_ids(f);
            keywords.put(f,id);
            qual_lookup.put(id,false);
            return id;
        }


        uint32_t make_keyword(const std::string& name) {
            uint32_t id = reg_id(name);
            keywords.put(name,id);
            return id;
        }

        void add_alias(const std::string& name, uint32_t type) {
            keywords.put(name,type);
        }

        uint32_t add_function(const std::string& f, Handler x_handler, uint32_t size, uint32_t return_type, std::string help_string = "") {
            uint32_t id = reg_id(f);
            keywords.put(f,id);
            if(return_type!=0) {
                r_handlers[id] = [this](Context& ctx) {
                    standard_sub_process(ctx);
                    //:/
                };
                Value val = make_global_value(); 
                val.type(return_type);
                val.size(size);
                associated_values.put(id,val);
            }
            x_handlers[id] = x_handler;
            if(!help_string.empty()) {
                help_handlers[id] = [this,help_string](Context& ctx){
                    resolve_help_message(ctx,help_string);
                };
            }
            return id;
        }
        uint32_t add_function(const std::string& f, Handler x_handler, uint32_t return_type) {return add_function(f,x_handler,size_of(return_type),return_type);}
        uint32_t add_function(const std::string& f, Handler x_handler, std::string help_string = "") {return add_function(f,x_handler,0,0,help_string);}
        void also_called(const std::string& alias, const std::string& f) {
            if(keywords.hasKey(f)) {
                keywords.put(alias,keywords.get(f));
            }
        }



        map<std::string,uint32_t> tokenized_keywords;

        map<char,bool> char_is_split;

        map<char, Handler> tokenizer_functions;
        map<uint32_t, Handler> tokenizer_state_functions;
        Handler tokenizer_default_function = nullptr;



        map<uint32_t,list<std::function<void()>>> token_registers;
        size_t make_tokenized_keyword(const std::string& token_name, size_t default_id = 0, uint32_t registeryid = 0) {
            size_t id = default_id;
            if(default_id==0) {
                id = reg_id(token_name);
            }

            if(registeryid==0) {
                tokenized_keywords.put(token_name,id);
            }
            token_registers[registeryid] << [this,token_name,id]() {
                tokenized_keywords[token_name] = id;
            };
            return id;
        }

        uint32_t make_registering_tokenized_keyword(const std::string& token_name, size_t default_id = 0, uint32_t registeryid = 0) {
            uint32_t id = make_tokenized_keyword(token_name,default_id,registeryid);
            tokenizer_state_functions[id] = [this](Context& ctx){
                for(auto& f : token_registers[ctx.node().type()]) {f();}
                ctx.state(0); at_x-=1.0f; --ctx.index();
            };
            return id;
        }

        map<uint32_t,map<uint32_t,uint32_t>> token_combos;
        inline uint32_t combine_tokens(char a, char b, char c = '\0', char d = '\0') {
            return  (uint32_t(uint8_t(a)) << 24) |
                    (uint32_t(uint8_t(b)) << 16) |
                    (uint32_t(uint8_t(c)) << 8)  |
                    (uint32_t(uint8_t(d)));
        }
        uint32_t add_token_combo(const std::string& f, char a, char b, char c = '\0', char d = '\0') {
            uint32_t id = reg_id(f);
            token_combos[a].put(combine_tokens(a,b,c,d),id);
            return id;
        }
        int find_token_combo(Context& ctx) {
            char a = ctx.source().at(ctx.index());
            if(!token_combos.hasKey(a)) return 0;

            char c[4] = {a,'\0','\0','\0'};
            for(int i=1;i<4;i++) { //To safely fill without outrunning the length of source
                if(ctx.index()+i < ctx.source().length()) {
                    c[i] = ctx.source().at(ctx.index()+i);
                }
            }

            uint32_t zero = 0;
            map<uint32_t,uint32_t>& combos = token_combos.get(a);
            for(int i=3;i>0;i--) {
                uint32_t key = combine_tokens(c[0],c[1],c[2],c[3]);
                uint32_t result = combos.getOrDefault(key,zero);

                // printnl(" ",i,": ");
                // for(int m=0;m<4;m++) {
                //     printnl(c[m],"[",std::to_string(m),"]");
                // }
                // print(" : ",labels[result]);

                if(result!=0) {
                    ctx.node().type(result);
                    return i;
                }
                c[i] = '\0';
            }
            return 0;
        }

        size_t add_token(char c, const std::string& f) {
            size_t id = reg_id(f);
            tokenizer_functions[c] = [this,id,c](Context& ctx) {
                ctx.node(make_node(ctx.root(),0,0,"",at_x,at_y,at_z));
                int to_skip = find_token_combo(ctx);
                if(to_skip!=0) { 
                    ctx.node().name().push(c);
                    for(int i=0;i<to_skip;i++) {
                        ctx.index()++;
                        if(ctx.index()<ctx.source().length()) {
                            at_x+=1.0f;
                            ctx.node().name().push(ctx.source().at(ctx.index()));
                        }
                    }
                } else {
                    ctx.node().type(id);
                    ctx.node().name().push(c);
                }
                if(tokenizer_state_functions.hasKey(ctx.node().type())) {
                    ctx.state(ctx.node().type());
                }
                ctx.result().push(ctx.node());
            };
            char_is_split.put(c, true);
            return id;
        }


        list<size_t> discard_types;

        size_t to_decl_id(size_t id) {return id+1;}
        size_t to_unary_id(size_t id) {return id+2;}
        
        size_t lparen_id = add_token('(',"LPAREN");
        size_t rparen_id = add_token(')',"RPAREN");
        size_t comma_id = add_token(',',"COMMA");
        size_t lbracket_id = add_token('[', "LBRACKET");
        size_t rbracket_id = add_token(']', "RBRACKET");
        size_t lbrace_id = add_token('{', "LBRACE");
        size_t rbrace_id = add_token('}', "RBRACE");

        size_t in_alpha_id = reg_id("IN_ALPHA");
        size_t in_digit_id = reg_id("IN_DIGIT");
        size_t in_based_int_id = reg_id("IN_BASED_INT");
        size_t end_id = add_token(';',"END"); //Can commonly be changed to be a line return
        size_t quote_id = add_token('"',"QUOTE");
        size_t comment_id = reg_id("COMMENT");
        size_t single_quote_id = add_token('\'',"SINGLE_QUOTE");
        size_t backtick_id = add_token('`',"BACKTICK");

        Node tokenize(const std::string& code, Ptr rootptr = deadptr) {

            tokenized_keywords.clear(); 
            for(auto& f : token_registers[0]) {f();}

            if(!is_live(rootptr)) {
                uint32_t subunit_index;
                if(subunits.free.empty()) {
                    subunit_index = subunits.add_idx();
                } else {
                    subunit_index = subunits.free.pop();
                }

                Ptr newrootptr(uid,subunit_index,0,0,0);
                newrootptr.cache = &resolve_to_subunit(newrootptr); newrootptr.cachelevel = 3;
                rootptr = newrootptr;
            }
            Node root = make_root_node(rootptr);

            root.name("ROOT");
            root.z(at_z);
            node_col result = root.children();
            uint32_t state = 0;
            Context ctx = make_root_context(root);
            ctx.result_ptr() = result.make_weak();
            int& index = ctx.index();

            ctx.source(code);
            ctx.root(root);

            ctx.parent(unit_ctx);

            #if PRINT_ALL
            newline("tokenize pass");
            #endif

            if(!tokenizer_default_function) {
                print("GDSL::tokenize warning! No defined default function, please define one");
            }

            while (index<ctx.source().length()) {
                char c = ctx.source().at(index);
                Handler* func = nullptr;
                if(ctx.state()!=0&&tokenizer_state_functions.hasKey(ctx.state())) {
                    func = &tokenizer_state_functions.get(ctx.state());
                } else {
                    func = &tokenizer_functions.getOrDefault(c,tokenizer_default_function);
                }

                if(func) {
                    (*func)(ctx);
                }

                at_x += 1.0f;
                ++index;
                CHECK_ERROR_VAL(deadptr,"Error while tokenizing");
            }  

            #if PRINT_ALL
            int i = 0;
            for(int t=0;t<result.length();t++) {
                log(i++," ",labels[result.get(t).type()],": ",result.get(t).name());
            }
            endline();
            #endif

            unit_ctx = ctx.parent();

            recycle_column(ctx.source_ptr());
            recycle_context(ctx);

            return root;
        }

        void init_tokenizer() {
            // Literals_Unit::init();
            char_is_split.put(' ',true);
            char_is_split.put('\n',true);
            tokenizer_state_functions.put(in_alpha_id,[this](Context& ctx) {
                char c = ctx.source().at(ctx.index());
                if(char_is_split.getOrDefault(c,false)) {
                    ctx.state(0); 
                    at_x-=1.0f;
                    --ctx.index();
                    if(tokenized_keywords.hasKey(ctx.node().name().to_std())) {
                        uint32_t tokenized_type = tokenized_keywords.get(ctx.node().name().to_std());
                        ctx.node().type(tokenized_type);
                        if(tokenizer_state_functions.hasKey(tokenized_type)) {ctx.state(tokenized_type);}
                    } else {
                        ctx.node().type(ctx.node().type());
                    }
                    return;
                } else {
                    ctx.node().name().push(c);
                    if(ctx.index()+1==ctx.source().length()) {
                        ctx.state(0); 
                        if(tokenized_keywords.hasKey(ctx.node().name().to_std())) {
                            uint32_t tokenized_type = tokenized_keywords.get(ctx.node().name().to_std());
                            ctx.node().type(tokenized_type);
                            if(tokenizer_state_functions.hasKey(tokenized_type)) {ctx.state(tokenized_type);}
                        } else {
                            ctx.node().type(ctx.node().type());
                        }
                    }
                }
            });
    
            tokenizer_state_functions.put(in_digit_id,[this](Context& ctx) {
                char c = ctx.source().at(ctx.index());
                if(c=='.') {
                    ctx.node().type(float_id);
                } else if(c=='|') {
                    ctx.node().type(ptr_id);
                } else if(char_is_split.getOrDefault(c,false)) {
                    ctx.state(0); 
                    at_x-=1.0f;
                    --ctx.index();
                    return;
                } else if(std::isalpha(c)) {
                    if(ctx.node().name().to_std()=="0"&&(c=='x'||c=='X'||c=='b'||c=='B')) {
                        ctx.state(in_based_int_id);
                    } else {
                        ctx.state(in_alpha_id);
                    }
                }
                ctx.node().name().push(c);
            });

            tokenizer_state_functions.put(in_based_int_id,[this](Context& ctx) {
                char c = ctx.source().at(ctx.index());
                if(char_is_split.getOrDefault(c,false)) {
                    ctx.state(0);
                    at_x -= 1.0f;
                    --ctx.index();
                    return;
                }
            
                ctx.node().name().push(c);
            });


            tokenizer_functions[' '] = [this](Context& ctx) {
                //Just skip
            };
            tokenizer_functions['\t'] = [this](Context& ctx) {
                //Just skip
            };
            tokenizer_functions['\n'] = [this](Context& ctx) {
                at_y += 1.0f;
                at_x = -1.0f;
            };
    
            tokenizer_default_function = [this](Context& ctx) {
                char c = ctx.source().at(ctx.index());
                if(std::isalpha(c)) {
                    ctx.state(in_alpha_id);
                    ctx.node(make_node(ctx.root(),identifier_id,0,std::string(1,c),at_x,at_y,at_z));
                    ctx.result().push(ctx.node());
                }
                else if(std::isdigit(c)) {
                    ctx.state(in_digit_id);
                    ctx.node(make_node(ctx.root(),int_id,0,std::string(1,c),at_x,at_y,at_z));
                    ctx.result().push(ctx.node());
                }  else {
                    print("tokenize:default_function missing handling for char: ",c," [",(int)c,"]");
                }

                int to_skip = find_token_combo(ctx);
                if(to_skip!=0) {
                    ctx.state(0);
                    for(int i=0;i<to_skip;i++) {
                        ctx.index()++;
                        if(ctx.index()<ctx.source().length()) {
                            at_x+=1.0f;
                            ctx.node().name().push(ctx.source().at(ctx.index()));
                        }
                    }
                }
            };

            // tokenizer_default_function = [this](Context& ctx) {
            //     char c = ctx.source().at(ctx.index());
            //     int to_skip = find_token_combo(ctx);
            //     if(to_skip!=0) {
            //         ctx.node(make_node(0,0,"",at_x,at_y));
            //         ctx.node().name().push(c);
            //         for(int i=0;i<to_skip;i++) {
            //             ctx.index()++;
            //             if(ctx.index()<ctx.source().length()) {
            //                 at_x+=1.0f;
            //                 ctx.node().name().push(ctx.source().at(ctx.index()));
            //             }
            //         }
            //         ctx.result().push(ctx.node());
            //     } else {
            //         if(std::isalpha(c)) {
            //             ctx.state(in_alpha_id);
            //             ctx.node(make_node(identifier_id,0,std::string(1,c),at_x,at_y));
            //             ctx.result().push(ctx.node());
            //         } else if(std::isdigit(c)) {
            //             ctx.state(in_digit_id);
            //             ctx.node(make_node(int_id,0,std::string(1,c),at_x,at_y));
            //             ctx.result().push(ctx.node());
            //         }  else {
            //             print("tokenize:default_function missing handling for char: ",c);
            //         }
            //     }               
            // };
        }



        bool find_value_in_scope(Node node) {
            if(node.in_scope().value_table().hasKey(node.name().to_std())) {
                node.value(node.in_scope().value_table().get(node.name().to_std()));
                return true;
            }
            value_col vcol(uid, unitdata_col, global_value_table_idx);
            if(vcol.hasKey(node.name().to_std())) {
                node.value(vcol.get(node.name().to_std()));
                return true;
            }
            return false;
        }


        bool find_node_in_scope(Node node) {
            if(node.in_scope().node_table().hasKey(node.name().to_std())) {
                if(node.scopes().length()>0) node.scopes().clear();
                node.scopes().push(node.in_scope().node_table().get(node.name().to_std()));
                return true;
            }
            node_col ncol(uid, unitdata_col, global_node_table_idx);
            if(ncol.hasKey(node.name().to_std())) {
                node.scopes().push(ncol.get(node.name().to_std()));
                return true;
            }
            return false;
        }

        // Value distribute_value(QNode& node, const std::string& label, Value val) {
        //     if(node.value_table().hasKey(label)) {
        //         Value table_value = node.value_table().get(label);
        //         if(table_value.type() == 0) {
        //             table_value.copy(val);
        //             val = table_value;
        //         }
        //     } else {
        //         node.value_table().put(label, val);
        //     }
        //     for(int c = 0;c<node.children().length();c++) {
        //         QNode& child = node.children()[c].toQ();
        //         if(!child.scopes().empty()) {
        //             for(int s = 0;s<child.scopes().length();s++) {
        //                 QNode& scope = child.scopes().get(s).toQ();
        //                 if(scope.owner().idx==child.idx) {
        //                     val = distribute_value(scope,label,val);
        //                 }
        //             }
        //         }
        //     }
        //     return val;
        // }

        uint32_t hoisted_id = add_qual("hoisted");
        uint32_t global_qual = add_qual("global");

        Value distribute_value_children(Node node, const std::string& label, Value val) {
            for(int c = 0;c<node.children().length();c++) {
                Node child = node.children()[c];
                for(int s = 0;s<child.scopes().length();s++) {
                    Node scope = child.scopes().get(s);
                    if(scope.owner().idx==child.idx) {
                        val = distribute_value(scope,label,val,0);
                    }
                }
                val = distribute_value_children(child, label, val);
            }
            return val;
        }

        Value distribute_value(Node node, const std::string& label, Value val, int initial_hoist) {
            if(initial_hoist!=0) {
                Node climb = node;
                for(int i = 0; i < initial_hoist && is_live(climb.owner()); i++) {
                    climb = climb.owner().in_scope();
                }
                return distribute_value(climb, label, val, 0);
            }

            if(node.value_table().hasKey(label)) {
                Value table_value = node.value_table().get(label);
                if(table_value.type() == 0) {
                    table_value.copy(val,false);
                    val = table_value;
                }
            } else {
                node.value_table().put(label, val);
            }
            for(int c = 0;c<node.children().length();c++) {
                Node child = node.children()[c];
                if(!child.scopes().empty()) {
                    for(int s = 0;s<node.children()[c].scopes().length();s++) {
                        Node scope = child.scopes().get(s);
                        if(scope.owner().idx==child.idx) {
                            val = distribute_value(scope,label,val,0);
                        }
                    }
                }
                val = distribute_value_children(child,label,val);
            }
            return val;
        }

        Node distribute_node_children(Node node, const std::string& label, Node carry) {
            for(int c = 0;c<node.children().length();c++) {
                Node child = node.children()[c];
                for(int s = 0;s<child.scopes().length();s++) {
                    Node scope = child.scopes().get(s);
                    if(scope.owner().idx==child.idx) {
                        carry = distribute_node(scope,label,carry,0);
                    }
                }
                carry = distribute_node_children(child, label, carry);
            }
            return carry;
        }

        Node distribute_node(Node node, const std::string& label, Node carry, int inital_hoist) {
            if(inital_hoist!=0) {
                Node climb = node;
                for(int i = 0; i < inital_hoist && is_live(climb.owner()); i++) {
                    climb = climb.owner().in_scope();
                }
                return distribute_node(climb, label, carry, 0);
            }

            if(node.node_table().hasKey(label)) {
                Node table_node = node.node_table().get(label);
                if(table_node.name().length()==0) {
                    table_node.copy(carry);
                    carry = table_node;
                }
            } else {
                node.node_table().put(label, carry);
            }

            for(int c = 0;c<node.children().length();c++) {
                Node child = node.children()[c];
                if(!child.scopes().empty()) {
                    for(int s = 0;s<node.children()[c].scopes().length();s++) {
                        Node scope = child.scopes().get(s);
                        if(scope.owner().idx==child.idx) {
                            carry = distribute_node(scope,label,carry,0);
                        }
                    }
                }
                carry = distribute_node_children(child,label,carry);
            }
            return carry;
        }
 
        //Logging for the deep copy node
        #define LOG_DCN 0
        #if LOG_DCN
            #define UDCN(x) x
        #else
            #define UDCN(x)
        #endif

        void deep_copy_value(Value v, Value o) {
            v.copy(o,true); //This already does 90% of the work, all we're really doign here is marshaling ptr reallocation
            //assign(v,o); //This was causing problems, come back later and revise this.
        }

        //Make this cleaner later, probably when I do the normalization update and get more equipment
        //Experiment with a version that doesn't copy *evrything*, this is the biggest performance problem  right now in TwigSnap
        void deep_copy_node(Node n, Node o, map<uint32_t,Value>& value_alias_table, map<uint32_t,Node>& node_alias_table, Nodenet_Unit* n_unit = nullptr) {
            UDCN(uspan->newline("Deep copying "+node_info(o));)
            UDCN(uspan->newline("Initial fields");)
            if(!n_unit) {
                n_unit = dynamic_cast<Nodenet_Unit*>(retrive_unit(n.unit));
            }
            n.type(o.type());
            n.sub_type(o.sub_type());
            n.name(o.name().to_std());
            n.x(o.x());
            n.y(o.y());
            n.z(o.z());
            n.mute(o.mute());
            n.resolved(o.resolved());
            UDCN(uspan->endline();)
            UDCN(uspan->newline("Copy children");)
            n.children().clear();
            for(int i = 0; i < o.children().length(); i++) {
                if(n.type()==equals_id&&i==0&&o.children()[0].in_scope()!=o.children()[1].in_scope()) {
                    n.children() << o.children()[i]; //For function calls, don't deep copy the left argumnet.
                    //This again needs to be fxied up as *local* function calls do need this copy for aliasing
                    //Add to list of things to fix when normalization rolls around
                } else {
                    Node newc = n_unit->make_node(n);
                    deep_copy_node(newc, o.children()[i], value_alias_table, node_alias_table,n_unit);
                    n.children() << newc;
                }
            }
            UDCN(uspan->endline();)
            UDCN(uspan->newline("Copy quals");)
            n.quals().clear();
            for(int i = 0; i < o.quals().length(); i++) {
                if(o.quals()[i].mute()&&n.unit==o.unit) {
                    n.quals() << o.quals()[i];
                } else {
                    Node newq = n_unit->make_node(n);
                    deep_copy_node(newq, o.quals()[i], value_alias_table, node_alias_table,n_unit);
                    n.quals() << newq;
                }
            }
            UDCN(uspan->endline();)
            UDCN(uspan->newline("Copy value");)
            if(value_alias_table.hasKey(o.value().idx)) {
                Value aliased = value_alias_table.get(o.value().idx);
                n.value(aliased);
            } else {
                if(is_live(o.value())) {
                    if(!o.has_qual(global_qual)) {
                        if(!is_live(n.value())) {
                            n.value(n_unit->make_root_value(n));
                        }
                        deep_copy_value(n.value(),o.value());
                    } else {
                        n.value(o.value());
                    }
                }
            }
            UDCN(uspan->endline();)
            UDCN(uspan->newline("Copy scopes");)
            n.scopes().clear();
            for(int i = 0; i < o.scopes().length(); i++) {
                //print("Deciding to alias scope ",o.scopes()[i].idx);
                //print(node_to_string(o));
                if(node_alias_table.hasKey(o.scopes()[i].idx)) {
                    Node aliased = node_alias_table.get(o.scopes()[i].idx);
                    //print("Aliasing as ",aliased.idx);
                    n.scopes() << aliased;
                } else if(o.scopes()[i].owner()==o) {
                    Node news = n_unit->make_node(n);
                    n.scopes() << news;
                    //print("Deep copying as ",news.idx);
                    if(n.type()==func_decl_id) {
                        n.scopes()[i].owner(n);
                        value_alias_table.put(o.value().idx, n.value());
                        node_alias_table.put(o.scopes()[i].idx, n.scopes()[i]);
                        //print("Put ",o.scopes()[i].idx," node alias for : ",node_info(n.scopes()[i]));
                    }
                    deep_copy_node(news, o.scopes()[i], value_alias_table, node_alias_table,n_unit);
                    news.owner(n);
                } else {
                    //print("Leaving untouched");
                    n.scopes() << o.scopes()[i];
                }
            }
            UDCN(uspan->endline();)
            UDCN(uspan->newline("Resolve tables");)
            resolve_to_col(n).qset(node_value_table_offset,
                resolve_to_col(o).qget(node_value_table_offset), sizeof(Ptr));
            resolve_to_col(n).qset(node_node_table_offset,
                resolve_to_col(o).qget(node_node_table_offset), sizeof(Ptr));
        
            n.parent(o.parent_ptr());
            n.owner(o.owner_ptr());
            n.in_scope(o.in_scope_ptr());
            n.opt_str() = o.opt_str().to_std();

            if(n.type()==var_decl_id) {
                value_alias_table.put(o.value().idx, n.value());
            } 
            UDCN(uspan->endline();)
            UDCN(uspan->endline();)
        }
        
        Node node_to_basic_qual(Node node) {
            Node to_return = make_node(node);
            to_return.type(node.type());
            to_return.z(node.z());
            to_return.name() = node.name().to_std();
            return to_return;
        }
        Node value_to_qual(Node root, Value val, std::string name = "") {
            Node to_return = make_node(root);
            to_return.type(val.type()); to_return.sub_type(val.sub_type()); to_return.name() = name;
            to_return.z(0.0f);
            to_return.value(val);
            return to_return;
        }

        bool pure_set_binding_powers(uint32_t id, int lbp, int rbp) {
            MapCol<uint32_t,int>& left_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_left_binding_powers_ptr));
            MapCol<uint32_t,int>& right_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_right_binding_powers_ptr));
            left_binding_power[id] = lbp;
            right_binding_power[id] = rbp;

            //Kludge because I prefer this extra waste of performance over comprimising the ergonomics of the MapCol.
            list<CCol*> allbpcells = left_binding_power.allCells();
            allbpcells << right_binding_power.allCells();
            for(uint32_t i=0;i<allbpcells.length();i++) {
                allbpcells[i]->tag = int_id;
            }
            return true;
        }

        void set_binding_powers(uint32_t id, int lbp, int rbp) {
            MapCol<uint32_t,int>& left_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_left_binding_powers_ptr));
            MapCol<uint32_t,int>& right_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_right_binding_powers_ptr));
            left_binding_power[id] = lbp;
            right_binding_power[id] = rbp;
            if(labels[to_unary_id(id)]==labels[id]+"_unary") {
                left_binding_power[to_unary_id(id)] = lbp;
                right_binding_power[to_unary_id(id)] = rbp;
            }
            if(labels[to_decl_id(id)]==labels[id]+"_decl") {
                left_binding_power[to_decl_id(id)] = lbp;
                right_binding_power[to_decl_id(id)] = rbp;
            }

            //Kludge because I prefer this extra waste of performance over comprimising the ergonomics of the MapCol.
            list<CCol*> allbpcells = left_binding_power.allCells();
            allbpcells << right_binding_power.allCells();
            for(uint32_t i=0;i<allbpcells.length();i++) {
                allbpcells[i]->tag = int_id;
            }
        }

        void declare_variable(Node node, Value decl_value) {
            decl_value.sub_type(0);
            node.value(distribute_value(node.in_scope(), node.name().to_std(), decl_value, node.count_qual(hoisted_id)));
            node.value().type_scope(node.in_scope()); //The intent here is to provide provenace information, unsure if this should go before the distirbution or afer, and, if it should opperate on decl_value or not.
        }

        map<char,bool> registered_opperators;
        map<uint32_t,bool>  registered_operator_ids;
        map<uint32_t,bool>  overloaded_operator_ids;
        inline bool is_operator(uint32_t type) {
            return registered_operator_ids.getOrDefault(type,false);
        }
        inline bool is_pure_operator(uint32_t type) {
            return (registered_operator_ids.getOrDefault(type,false)&&!overloaded_operator_ids.getOrDefault(type,false));
        }

        map<uint32_t,bool> accepts_scope_from_opp;
        inline bool register_accepts_scope_from_opp(uint32_t id) {accepts_scope_from_opp[id] = true; return true;}
        inline bool does_type_accept_scope(uint32_t id) {return accepts_scope_from_opp.getOrDefault(id,false);}
        bool lambda_accepts_scope = register_accepts_scope_from_opp(lambda_id);

        size_t add_binary_operator(char c, const std::string& f, int lbp, int rbp, int use_id = -1) {
            size_t id = use_id;
            if(id==-1) {
                id = add_token(c,f);
            }
            size_t decl_id = reg_id(f+"_decl");
            size_t unary_id = reg_id(f+"_unary");
            set_binding_powers(id,lbp,rbp);
            registered_opperators[c] = true;
            registered_operator_ids.put(id,true);
            registered_operator_ids.put(decl_id,true);
            registered_operator_ids.put(unary_id,true);

            Handler handler = [this,decl_id,unary_id,c](Context& ctx){
                node_col children = ctx.node().children();
                standard_sub_process(ctx); //This causes us to double distribute because if the left term becomes a var decl from a user defined type it distirbutes itself, we don't overwritte though so its just wasted compute, not a bug
                
                ctx.node().quals() << copy_as_token(ctx.node());
                ctx.node().x(-1.0f); ctx.node().y(-1.0f);

                if(c=='[') {return;} //Because group is group it shouldn't do these things!
                
                if(children.length() == 2) {
                    Node type_term = children[0];
                    Node id_term = children[1];

                    ctx.node().name(type_term.name().to_std()+c+id_term.name().to_std());
                    //May need to commit the decls as tokens, check the stamp later when it isn't almost midnight
                    if(type_term.type()==var_decl_id||(is_live(type_term.value())&&type_term.value().type()==type_term.type())) {
                        ctx.node().type(decl_id);
                        ctx.node().value(make_value(type_term.value()));
                        ctx.node().value().copy(type_term.value(),true);
                        ctx.node().value().quals().push(value_to_qual(ctx.node(),type_term.value()));
                        ctx.node().name(id_term.name().to_std());
                        if(id_term.value().type()==0) { //If this is a decleration
                            declare_variable(ctx.node(),ctx.node().value());
                            ctx.node().children().clear();
                        } else { //If this is a reinterpret like for a cast
                            ctx.node().children().removeAt(0);
                        }
    
                        
                    }
                } else if(children.length() == 1) {
                    Node type_term = children[0];
                    ctx.node().name(c+type_term.name().to_std());
                    ctx.node().type(unary_id);
                    if(is_live(type_term.value())) {
                        if(!is_live(ctx.node().value())) ctx.node().value(make_value(type_term.value()));
                        ctx.node().value().copy(type_term.value(),true);
                    }
                } 
            };
            t_handlers[id] = handler;
            t_handlers[unary_id] = handler;

            r_handlers[id] = [this](Context& ctx){
                if(is_live(ctx.node().value()) && ctx.node().value().type() != 0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) {
                    ctx.node().value(make_root_value(ctx.node(),void_id));
                }
            };

            Handler shandler = [this](Context& ctx){
                if(!ctx.node().children().empty()) {
                    standard_direct_pass(ctx.node());
                }

                if(ctx.index()+1>=ctx.result().length()) {
                    return;
                }

                Node right = ctx.result()[ctx.index()+1];
                if(right.type()==lbrace_id) {
                    if(!ctx.node().children().empty()) {
                        if(ctx.node().type()==dot_id||does_type_accept_scope(ctx.node().children().last().type())) { //<- add a registry for this later
                            ctx.node().children().last().children() << ctx.result().take(ctx.index()+1);
                            return;
                        }
                    }
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                }                
            };
            s_handlers[id] = shandler;
            s_handlers[unary_id] = shandler;

            Handler xhandler = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
            };
            x_handlers[id] = xhandler;
            x_handlers[unary_id] = xhandler;
            x_handlers[decl_id] = [this](Context& ctx){
                fire_quals(ctx,ctx.node().value());
            };
            return id;
        }

        size_t register_binary_operator(int use_id, int lbp, int rbp) {
            return add_binary_operator(' ',labels[use_id],lbp,rbp,use_id);
        }

        size_t plus_id = add_binary_operator('+',"PLUS", 14, 14);
            bool set_unary_plus_bp = pure_set_binding_powers(to_unary_id(plus_id),18,18);
        size_t dash_id = add_binary_operator('-',"DASH", 14, 14);
            bool set_unary_dash_bp = pure_set_binding_powers(to_unary_id(dash_id),18,18);
        size_t star_id = add_binary_operator('*',"STAR", 16, 16);
            bool set_unary_star_bp = pure_set_binding_powers(to_unary_id(star_id),18,18);
        size_t slash_id = add_binary_operator('/',"SLASH", 16, 16);
        size_t percent_id = add_binary_operator('%',"PERCENT", 16, 16);
        size_t rangle_id = add_binary_operator('>',"RANGLE", 12, 12);
        size_t langle_id = add_binary_operator('<',"LANGLE", 12, 12);
        size_t bang_id = add_binary_operator('!',"BANG", 18, 18);
        size_t equals_id = add_binary_operator('=', "EQUALS", 2, 1);
        size_t caret_id = add_binary_operator('^',"CARET", 9, 9);
        size_t dollar_id = add_binary_operator('$',"DOLLAR", 22, 22);
        size_t amp_id = add_binary_operator('&',"AMPERSAND", 10, 10);
            bool set_unary_amp_bp = pure_set_binding_powers(to_unary_id(amp_id),18,18);
        size_t tilde_id = add_binary_operator('~', "TILDE", 13, 13);
            bool set_unary_tilde_bp = pure_set_binding_powers(to_unary_id(tilde_id),18,18);
        size_t dot_id = add_binary_operator('.', "DOT", 22, 22);
        size_t pipe_id = add_binary_operator('|', "PIPE", 8, 8);
        uint32_t qmark_id = add_binary_operator('?',"QMARK",4,3);
        uint32_t property_id = add_binary_operator(':',"COLON",5,3);
        uint32_t hash_id = add_binary_operator('#',"HASH",28,28);

        uint32_t group_id = add_binary_operator('[',"GROUP",26,26,reg_id("GROUP"));
        uint32_t tscope_id = reg_id("TSCOPE");

        uint32_t  add_binding_token_combo(const std::string& f, int lbp, int rbp, char a, char b, char c = '\0', char d = '\0') {
            uint32_t id = add_token_combo(f,a,b,c,d);
            set_binding_powers(id,lbp,rbp);
            registered_operator_ids[id] = true;
            r_handlers[id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
            };
            Handler shandler = [this](Context& ctx){ //This is nessecary for closures
                if(!ctx.node().children().empty()) {
                    standard_direct_pass(ctx.node());
                }

                if(ctx.index()+1>=ctx.result().length()) {
                    return;
                }

                Node right = ctx.result()[ctx.index()+1];
                if(right.type()==lbrace_id) {
                    if(!ctx.node().children().empty()) {
                        if(does_type_accept_scope(ctx.node().children().last().type())) { 
                            ctx.node().children().last().children() << ctx.result().take(ctx.index()+1);
                            return;
                        }
                    }
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                }                    
            };
            s_handlers[id] = shandler;

            Handler xhandler = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
            };
            x_handlers[id] = xhandler;
            return id;
        }
        uint32_t add_binding_token_combo(const std::string& f, int lbp, int rbp, char a, char b, char c, char d, Handler xhandler, uint32_t size = 0, uint32_t type = 0) {
            uint32_t id = add_binding_token_combo(f,lbp,rbp,a,b,c,d);
            if(type!=0) {
                r_handlers[id] = [this,size,type](Context& ctx){
                    if(is_live(ctx.node().value())) return;
                    standard_sub_process(ctx);
                    ctx.node().value(make_root_value(ctx.node(),type));
                    resolve_overload(ctx);
                };
            }
            x_handlers[id] = xhandler;
            return id;
        }
        uint32_t add_binding_token_combo(const std::string& f, int lbp, int rbp, char a, char b, char c, Handler xhandler, uint32_t size = 0, uint32_t type = 0) {
            return add_binding_token_combo(f,lbp,rbp,a,b,c,'\0',xhandler,size,type);
        }
        uint32_t add_binding_token_combo(const std::string& f, int lbp, int rbp, char a, char b, Handler xhandler, uint32_t size = 0, uint32_t type = 0) {
            return add_binding_token_combo(f,lbp,rbp,a,b,'\0','\0',xhandler,size,type);
        }

        uint32_t add_binding_unary_token_combo(const std::string& f, int lbp, int rbp, char a, char b, char c = '\0', char d = '\0') {
            uint32_t id = add_binding_token_combo(f,lbp,rbp,a,b,c,d);
            intentional_unary[id] = true;
            return id;
        }
        uint32_t add_binding_unary_token_combo(const std::string& f, int lbp, int rbp, char a, char b, char c, char d, Handler xhandler, uint32_t size = 0, uint32_t type = 0) {
            uint32_t id = add_binding_token_combo(f,lbp,rbp,a,b,c,d,xhandler,size,type);
            intentional_unary[id] = true;
            return id;
        }
        uint32_t add_binding_unary_token_combo(const std::string& f, int lbp, int rbp, char a, char b, char c, Handler xhandler, uint32_t size = 0, uint32_t type = 0) {
            uint32_t id = add_binding_token_combo(f,lbp,rbp,a,b,c,'\0',xhandler,size,type);
            intentional_unary[id] = true;
            return id;
        }
        uint32_t add_binding_unary_token_combo(const std::string& f, int lbp, int rbp, char a, char b, Handler xhandler, uint32_t size = 0, uint32_t type = 0) {
            uint32_t id = add_binding_token_combo(f,lbp,rbp,a,b,'\0','\0',xhandler,size,type);
            intentional_unary[id] = true;
            return id;
        }

        uint32_t dash_rangle_id = add_binding_token_combo("DASH_RANGLE",22,22,'-','>');

        uint32_t plus_plus_id = add_binding_unary_token_combo("PLUS_PLUS",22,-1,'+','+');
        uint32_t dash_dash_id = add_binding_unary_token_combo("DASH_DASH",22,-1,'-','-');
        uint32_t plus_plus_plus_id = add_binding_unary_token_combo("PLUS_PLUS_PLUS",22,-1,'+','+','+');
        uint32_t plus_equals_plus_id = add_binding_unary_token_combo("PLUS_EQUALS_PLUS",22,-1,'+','=','+');
        uint32_t plus_equals_id = add_binding_token_combo("PLUS_EQUALS",2,1,'+','=');
        uint32_t dash_equals_id = add_binding_token_combo("DASH_EQUALS",2,1,'-','=');
        uint32_t star_equals_id = add_binding_token_combo("STAR_EQUALS",2,1,'*','=');
        uint32_t slash_equals_id = add_binding_token_combo("SLASH_EQUALS",2,1,'/','=');

        uint32_t dot_dot_dot_id = add_binding_token_combo("DOT_DOT_DOT",22,22,'.','.','.');
        uint32_t dot_query_id = add_binding_token_combo("DOT_QUERY",22,22,'.','?');

        uint32_t langle_langle_id = add_binding_token_combo("LANGLE_LANGLE",13,13,'<','<');
        uint32_t rangle_rangle_id = add_binding_token_combo("RANGLE_RANGLE",13,13,'>','>');

        uint32_t equals_equals_id =  add_binding_token_combo("EQUALS_EQUALS",11,11,'=','=');
        uint32_t equals_equals_equals_id =  add_binding_token_combo("EQUALS_EQUALS_EQUALS",11,11,'=','=','=');
        uint32_t bang_equals_id =  add_binding_token_combo("BANG_EQUALS",11,11,'!','=');
        uint32_t langle_equals_id =  add_binding_token_combo("LANGLE_EQUALS",12,12,'<','=');
        uint32_t rangle_equals_id =  add_binding_token_combo("RANGLE_EQUALS",12,12,'>','=');
        uint32_t amp_amp_id =  add_binding_token_combo("AMP_AMP",7,7,'&','&');
        uint32_t pipe_pipe_id =  add_binding_token_combo("PIPE_PIPE",6,6,'|','|');

        uint32_t equals_rangle_id =  add_binding_token_combo("EQUALS_RANGLE",1,-1,'=','>');

        uint32_t amp_equals_id =  add_binding_token_combo("AMP_EQUALS",2,1,'&','=');
        uint32_t pipe_equals_id =  add_binding_token_combo("PIPE_EQUALS",2,1,'|','=');
        uint32_t caret_equals_id =  add_binding_token_combo("CARET_EQUALS",2,1,'^','=');
        uint32_t langle_langle_equals_id =  add_binding_token_combo("LANGLE_LANGLE_EQUALS",2,1,'<','<','=');
        uint32_t rangle_rangle_equals_id =  add_binding_token_combo("RANGLE_RANGLE_EQUALS",2,1,'>','>','=');

        uint32_t random_combo_id = add_token_combo("RANDOM",'|','*','^','+');

        uint32_t arguments_id = reg_id("ARGUMENTS"); //For function calls

        void take_right(Context ctx, int amt) {
            for(int i = 0; i<amt; i++) {
                ctx.index()+=(i+1);
                if(ctx.index() < ctx.result().length()) {
                    process_node(ctx,ctx.result().get(ctx.index()));
                }
                for(int r=0;r<ctx.result().length();r++) {
                    if(ctx.result()[r]==ctx.node()) {ctx.index() = r;}
                }
            }

            for(int i = 0; i<amt; i++) {
                if(ctx.index() + 1 < ctx.result().length()) {
                    ctx.node().children() << ctx.result().take(ctx.index() + 1);
                } 
            }
        }
        void take_left(Context ctx, int amt) {
            for(int i = 0; i<amt; i++) {
                if(ctx.index() - 1 >= 0) {
                    ctx.node().children().insert(0,ctx.result().take(ctx.index() - 1));
                    ctx.index()--;
                }
            }
        }

        inline bool is_unary_id(uint32_t id) {
            if(intentional_unary.getOrDefault(id,false)) {return true;}

            const std::string& label = labels[id];
            const std::string suffix = "_unary";
            return label.size() >= suffix.size() && label.compare(label.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        Node a_stage_bind_left(Context& ctx, Node node, Node left, int depth) {
            MapCol<uint32_t,int>& left_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_left_binding_powers_ptr));
            MapCol<uint32_t,int>& right_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_right_binding_powers_ptr));

            int left_bp = left_binding_power.getOrDefault(node.type(), -1);
            int right_bp = right_binding_power.getOrDefault(node.type(), -1);
            // uspan->newline("On "+node.name().to_std());
            // uspan->log("Binding powers, left: ",left_bp," right: ",right_bp);
            if(depth==0) {
                // uspan->log("Before (index ",ctx.index(),"):  \n",node_to_string(ctx.root()));
            }

            if(left_bp == -1 && right_bp == -1) {                
                // uspan->endline();
                return deadptr;
            }
            
            if(is_live(left) && left_bp > 0 && !discard_types.has(left.type())) {
                int left_left_bp = left_binding_power.getOrDefault(left.type(), -1);
                int left_right_bp = right_binding_power.getOrDefault(left.type(), -1);
                // uspan->log("To my left: ",node_info(left));
                // uspan->log("Left's binding powers, left: ",left_left_bp," right: ",left_right_bp);

                bool right_associative = right_bp < left_bp; //lbp > rbp means right assoc
                bool should_steal = left_bp > (right_associative ? left_right_bp : left_left_bp);
                if(should_steal) {
                    // uspan->log("May insert into left because my left binding power is greater than left's ",right_associative?"right binding power":"left binding power");
                }

                //!intentional_unary.getOrDefault(left.type(),false
                if(is_unary_id(left.type())&&left.children().empty()) {
                    should_steal = true;
                    // uspan->log("May insert into left because it is unary and has no children");
                }
                if(!left.children().empty()) {
                    if(!is_unary_id(left.type())&&left.children().length()==1) {
                        should_steal = true;
                        // uspan->log("May insert into left because it has one child");
                    }
                    else if(discard_types.has(left.children().last().type())) {
                        // uspan->log("Going to otter because the last child of left is a discard type");
                        goto otter;
                    }
                }

                Node target = left;
                if(left_right_bp!=-1 && should_steal && !left.has_qual(lparen_id) && !left.has_qual(rbracket_id) && (node.type()!=lparen_id||left.type()!=group_id)) {
                    if((is_unary_id(left.type())&&left.children().length()==1)||left.children().length()>1) {
                        // uspan->log("Swapping because ",is_unary_id(left.type())?"left has one child and is unary":"left has more than one child",": "+node_info(left.children().last()));
                        target = a_stage_bind_left(ctx,node,left.children().last(),depth+1);
                        if(!is_live(target)) {goto otter;}
                        if(target == node) {target = left;}
                    }
                    insert_target:
                    if(depth==0) {
                        if((is_unary_id(target.type())&&target.children().length()==1)||target.children().length()>1) {
                            // uspan->log("Swapping because ",is_unary_id(target.type())?"target has one child and is unary":"target has more than one child",": "+node_info(target.children().last()));
                            node.children() << target.children().pop();
                        } else {
                            if(!discard_types.has(node.type())) {
                                if(node.name().length()==1) {
                                    node.type(to_unary_id(node.type()));
                                }
                            }
                        }
                        // uspan->log("Inserting into target ",(right_binding_power.getOrDefault(target.type(), -1)!=-1)?"because it has a right binding power":"because we should swap",": "+node_info(target));
                        target.children() << ctx.result().take(ctx.index());
                    } else {
                        // uspan->endline();
                    }
                    return target;
                } else {
                    if(left_right_bp!=-1 && !left.has_qual(lparen_id)&&!left.has_qual(rbracket_id)&&(node.type()!=lparen_id||left.type()!=group_id)) {
                        if((is_unary_id(left.type())&&left.children().length()==1)||left.children().length()>1) {
                            target = a_stage_bind_left(ctx,node,left.children().last(),depth+1);
                            if(!is_live(target)) {goto otter;}
                    
                            if(target!=node) {
                                if((is_unary_id(target.type())&&target.children().empty())
                                    ||(!is_unary_id(target.type())&&target.children().length()==1)) {
                    
                                    // uspan->log("Propagating vacant operand target: ",node_info(target));
                                    goto insert_target;
                                }
                            }
                        }
                    }
                    if(depth==0) {
                        // uspan->log("Taking left ",((left_right_bp==-1)?"because left has no right binding power":(left.has_qual(lparen_id)?"because left was formed by parens":"")),": "+node_info(left));
                        node.children() << left;
                        ctx.result().removeAt(ctx.index() - 1);
                    } else {
                        // uspan->endline();
                    }
                    return node;
                }
            } else {
                otter:
                if(depth>0) {
                    // uspan->endline(); 
                    return deadptr;
                }
                if(!discard_types.has(node.type())) {
                    if(node.name().length()==1) { //Only single char opperators can be made unary like this
                        node.type(to_unary_id(node.type()));
                    }
                }
                ctx.index()++;
            }
            if(depth>0) {
                // uspan->endline();
            }
            return deadptr;
        }

        void init_stage_a() {
            discard_types.push_if_absent(undefined_id);
            discard_types.push_if_absent(end_id);
            discard_types.push_if_absent(lparen_id);
            discard_types.push_if_absent(rparen_id);
            discard_types.push_if_absent(lbrace_id);
            discard_types.push_if_absent(rbrace_id);
            discard_types.push_if_absent(lbracket_id);
            discard_types.push_if_absent(rbracket_id);
            //discard_types.push_if_absent(rbrace_id);
            discard_types.push_if_absent(comma_id);

            discard_types.push_if_absent(return_id);

            registered_operator_ids.put(tscope_id,true); //<- so it can overload and such


            a_handlers.default_function = [this](Context& ctx) {
                MapCol<uint32_t,int>& left_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_left_binding_powers_ptr));
                MapCol<uint32_t,int>& right_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_right_binding_powers_ptr));

                int left_bp = left_binding_power.getOrDefault(ctx.node().type(), -1);
                int right_bp = right_binding_power.getOrDefault(ctx.node().type(), -1);
               
                if(left_bp == -1 && right_bp == -1) {
                    return;
                }

                a_stage_bind_left(ctx,ctx.node(),ctx.left(),0);

                if(right_bp != -1 && ctx.index() < ctx.result().length()) {
                    Node next = ctx.result().get(ctx.index());
                    int next_lbp = left_binding_power.getOrDefault(next.type(), -1);
                    // uspan->log("To my right: ",node_info(next));
                    // uspan->log("Right's binding powers, left: ",next_lbp," right: ",right_binding_power.getOrDefault(next.type(), -1));
                    if(next_lbp == -1 && !discard_types.has(next.type())) { //It's an atom so we grab it
                        ctx.node().children() << ctx.result().take(ctx.index());
                        // uspan->log("Taking right because I have a right binding power and my right does not have a left binding power: "+node_info(ctx.node().children().last()));
                    } else {
                        // uspan->log("Leaving right because ",(next_lbp==-1)?"it has no left binding power":"it is a discard type");
                    }
                }
                ctx.index()--;

                // uspan->log("After (index ",ctx.index(),"):\n"+node_to_string(ctx.root()));
                // uspan->endline();
            };

        
    
            for(int m = 0; m<2; m++) {
                uint32_t open_id = m==0?rparen_id:rbracket_id;
                uint32_t close_id = m==0?lparen_id:lbracket_id;

                MapCol<uint32_t,int>& left_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_left_binding_powers_ptr));
                if(close_id==lparen_id) {
                    left_binding_power[close_id] = 24;
                } else if(close_id==lbracket_id) {
                    left_binding_power[close_id] = 22;
                }

                a_handlers[open_id] = [this,close_id](Context& ctx) {
                    // uspan->newline("On "+labels[close_id]);
                    // uspan->log("Paren before (index ",ctx.index(),"):\n",node_to_string(ctx.root()));
                    ctx.result().removeAt(ctx.index());
                    Node on_right = deadptr;
                    if(ctx.result().length()>ctx.index()) {
                        on_right = ctx.result().get(ctx.index());
                        // uspan->log("On right: ",node_info(on_right));
                    }
                    int i = ctx.index()-1;
                    list<Node> gathered;
                    while(i>=0) {
                        Node on = ctx.result().get(i);
                        // uspan->log("On: ",node_info(on));
                        node_col on_from = ctx.result();
                        while(!on.children().empty()&&on.type()!=close_id) {
                            on_from = on.children();
                            on = on.children().last();
                            // uspan->log("Checking: ",node_info(on));
                        }
                        Node on_left = deadptr; //This logic was added just to handle the lambda arguments case, it's subject to future correction as nessecary
                        node_col left_from = ctx.result();
                        if(i>0) {
                            on_left = ctx.result().get(i-1);
                            while(!on_left.children().empty()&&on_left.type()!=group_id&&on_left.type()!=lparen_id&&on_left.type()!=lbracket_id) {
                                left_from = on_left.children();
                                on_left = on_left.children().last();
                            }
                        }
                        if(is_live(on_left)) {
                            // uspan->log("On left: ",node_info(on_left));
                        }
                        if(on.type()==close_id) {
                            gathered.reverse();

                            // uspan->log("On closing type");
                            
                            //If the paren holds a group, we're a lambda argument like [l, n](int i) and so we need to create the arguments structure.
                            if(close_id==lparen_id&&(on.children().length()==1&&on.children()[0].type()==group_id)) {
                                Node grouper = on.children().take(0);
                                grouper.children().push(on);
                                for(int j=0;j<on_from.length();j++) {
                                    if(on_from[j]==on) {on_from.col().set(j,(void*)&grouper); break;}
                                }
                                for(auto g : gathered) on.children() << g;

                                on.type(arguments_id);
                                grouper.type(lambda_id);

                                ctx.index(i);
                                on.quals() << turn_into_token(ctx.node());
                                break;
                            }

                            // if(close_id!=lparen_id||(ctx.result().length()<i+1&&ctx.result().get(i+1).type()!=rbracket_id)) { //So we can call functions inside brackets like arr[stoi(s)];
                            //     if(is_live(on_left)&&(on_left.type()==group_id||on_left.type()==lbracket_id)) { //For lambda arguments and lambda calls from indexed lists like arr[i](args)
                            //         for(auto g : gathered) on.children() << g;
                            //         if(close_id==lparen_id) {
                            //             on.type(arguments_id);
                            //             on_left.children().push(on_from==ctx.result()?ctx.result().take(i):on_from.pop());
                            //             ctx.index(i+(on_from==ctx.result()?1:0)); //I'm not sure if this is the right index or not, it should be noticble if it causes issues though
                            //         } else if(close_id==lbracket_id) { //For nested arrays like arr[0][1][2] 
                            //             //^ this is probably unessecary now that we promote lbrackets to groups.
                            //             on.children().insert(0, left_from==ctx.result()?ctx.result().take(i-1):left_from.pop());
                            //             ctx.index(i-1);
                            //             // uspan->log(green("PROMOTION LOGIC"));
                            //         }
                            //         break;
                            //     }
                            // }


                            bool was_given_children = false;
                            if(on.children().empty()) {
                                // uspan->log("Giving children to on because it has none");
                                for(auto g : gathered)
                                    on.children() << g;
                                was_given_children = true;
                            }
                            if(close_id!=lbracket_id) { //Brackets remain after a gather
                                Node token_on = copy_as_token(on);

                                if(!on.children().empty()) {
                                    on.copy(on.children().take(0));
                                    // uspan->log("Copying first child, now: ",node_info(on));
                                    if(was_given_children) {
                                        // uspan->log("Adding children again because was given them before");
                                        for(int g=1;g<gathered.length();g++) {
                                            on.children() << gathered[g];
                                        }
                                    }
                                }

                                on.quals() << token_on; //Copy the lparen
                            } else {
                                on.type(group_id); //Promote the lbracket to a group instead, so it can be bound
                            }
                            on.quals() << turn_into_token(ctx.node()); //Copy the rparen

                            if(!was_given_children) {
                                if(on.children().empty()||close_id==lbracket_id) {
                                    // uspan->log("Taking children because was not given children and ",close_id==lbracket_id?"I'm a bracket":"I had no children");
                                    for(auto g : gathered)
                                        on.children() << g;
                                } else { //This case if for things like int main(int a), where we want the gathered to go under main, not int
                                    // uspan->log("Giving children to last child because was not given children and ",close_id==lbracket_id?"I'm not a bracket":"I had children");
                                    for(auto g : gathered)
                                        on.children().last().children() << g;
                                }
                            }
                            ctx.index(i);
                            break;
                        } else {
                            gathered << ctx.result().take(i);
                            i--;
                        }
                    }
                    if(i < 0) {
                        ctx.result().push(ctx.node()); //Return the rparen to carry the error
                        print(red("rparen:a_handler unmatched closing paren"));
                    }
                    // uspan->log("Paren after (index ",ctx.index(),"):\n",node_to_string(ctx.root()));
                    // uspan->endline();
                };
            }
    
            a_handlers[identifier_id] = [this](Context& ctx){
                if(is_live(ctx.left()) && ctx.left().type() == identifier_id) {
                    while(ctx.index() < ctx.result().length() && ctx.result().get(ctx.index()).type() == identifier_id) {
                        ctx.left().children() << ctx.result().take(ctx.index());
                    }
                    ctx.index()--;
                } 
            };

                // a_handlers.default_function = [this](Context& ctx) {
            //     MapCol<uint32_t,int>& left_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_left_binding_powers_ptr));
            //     MapCol<uint32_t,int>& right_binding_power = interpret_col_as<MapCol<uint32_t,int>>(resolve_to_col(global_right_binding_powers_ptr));

            //     int left_bp = left_binding_power.getOrDefault(ctx.node().type(), -1);
            //     int right_bp = right_binding_power.getOrDefault(ctx.node().type(), -1);
            //     uspan->newline("On "+ctx.node().name().to_std());
            //     uspan->log("Binding powers, left: ",left_bp," right: ",right_bp);
            //     uspan->log("Before (index ",ctx.index(),"):  \n",node_to_string(ctx.root()));

            //     if(left_bp == -1 && right_bp == -1) {                
            //         uspan->endline();
            //         return;
            //     }
                
            //     if(is_live(ctx.left()) && left_bp > 0 && !discard_types.has(ctx.left().type())) {
            //         int left_left_bp = left_binding_power.getOrDefault(ctx.left().type(), -1);
            //         int left_right_bp = right_binding_power.getOrDefault(ctx.left().type(), -1);
            //         uspan->log("To my left: ",node_info(ctx.left()));
            //         uspan->log("Left's binding powers, left: ",left_left_bp," right: ",left_right_bp);
    
            //         bool right_associative = right_bp < left_bp; //lbp > rbp means right assoc
            //         bool should_steal = left_bp > (right_associative ? left_right_bp : left_left_bp);
            //         if(should_steal) {
            //             uspan->log("May insert into left because my left binding power is greater than left's ",right_associative?"right binding power":"left binding power");
            //         }

            //         //!intentional_unary.getOrDefault(ctx.left().type(),false

            //         if(!ctx.left().children().empty()) {
            //             if(!is_unary_id(ctx.left().type())&&ctx.left().children().length()==1) {
            //                 should_steal = true;
            //                 uspan->log("May insert into left because it has one child");
            //             }
            //             else if(discard_types.has(ctx.left().children().last().type())) {
            //                 uspan->log("Going to otter because the last child of left is a discard type");
            //                 goto otter;
            //             }
            //         }

            //         if(left_right_bp!=-1 && should_steal && !ctx.left().has_qual(lparen_id) && (ctx.node().type()!=lparen_id||ctx.left().type()!=group_id)) {


            //             //EXPERIMENTAL LOGIC
            //                 Node target = ctx.left();
            //                 while(!target.children().empty()) {
            //                     if(target.children().length()==1&&!is_unary_id(target.type())) {break;}
            //                     Node candidate = target.children().last();
            //                     int candidate_lbp = left_binding_power.getOrDefault(candidate.type(), -1);
            //                     int candidate_rbp = right_binding_power.getOrDefault(candidate.type(), -1);
                        
            //                     bool may_descend = candidate_rbp!=-1&&left_bp>(right_associative?candidate_rbp:candidate_lbp)
            //                         &&!discard_types.has(candidate.type())
            //                         &&!candidate.has_qual(lparen_id)
            //                         &&(ctx.node().type() != lparen_id||candidate.type()!=group_id);
                        
            //                     if(!may_descend) break;
                        

            //                     if(candidate.children().empty()) break;  //<- PROVISIONAL
            //                     if(discard_types.has(candidate.children().last().type())) {
            //                         break;
            //                     }
            //                     uspan->log("Descending into: ",node_info(candidate));
            //                     target = candidate;
            //                 }
            //                 uspan->log("Final insertion target: ",node_info(target));
                        
            //                 if((is_unary_id(target.type())&&target.children().length() == 1)||target.children().length() > 1) {
            //                     uspan->log("Swapping because ",is_unary_id(target.type())?"target has one child and is unary":"target has more than one child",": "+node_info(target.children().last()));
            //                     ctx.node().children() << target.children().pop();
            //                 }
            //                 uspan->log("Inserting into target ",(right_binding_power.getOrDefault(target.type(), -1)!=-1)?"because it has a right binding power":"because we should swap",": "+node_info(target));
            //                 target.children() << ctx.result().take(ctx.index());
            //             //END EXPERIMENTAL
                    

            //             // if((is_unary_id(ctx.left().type())&&ctx.left().children().length()==1)||ctx.left().children().length()>1) {
            //             //     uspan->log("Swapping because ",is_unary_id(ctx.left().type())?"left has one child and is unary":"left has more than one child",": "+node_info(ctx.left().children().last()));
            //             //     ctx.node().children() << ctx.left().children().pop();
            //             // }
            //             // uspan->log("Inserting into left ",(left_right_bp!=-1)?"because it has a right binding power":"because we should swap",": "+node_info(ctx.left()));
            //             // ctx.left().children() << ctx.result().take(ctx.index());
            //         } else {
            //             uspan->log("Taking left ",((left_right_bp==-1)?"because left has no right binding power":(ctx.left().has_qual(lparen_id)?"because left was formed by parens":"")),": "+node_info(ctx.left()));
            //             ctx.node().children() << ctx.left();
            //             ctx.result().removeAt(ctx.index() - 1);
            //         }
            //     } else {
            //         otter:
            //         if(!discard_types.has(ctx.node().type())) {
            //             if(ctx.node().name().length()==1) { //Only single char opperators can be made unary like this
            //                 ctx.node().type(to_unary_id(ctx.node().type()));
            //             }
            //         }
            //         ctx.index()++;
            //     }

            //     if(right_bp != -1 && ctx.index() < ctx.result().length()) {
            //         Node next = ctx.result().get(ctx.index());
            //         int next_lbp = left_binding_power.getOrDefault(next.type(), -1);
            //         uspan->log("To my right: ",node_info(next));
            //         uspan->log("Right's binding powers, left: ",next_lbp," right: ",right_binding_power.getOrDefault(next.type(), -1));
            //         if(next_lbp == -1 && !discard_types.has(next.type())) { //It's an atom so we grab it
            //             ctx.node().children() << ctx.result().take(ctx.index());
            //             uspan->log("Taking right because I have a right binding power and my right does not have a left binding power: "+node_info(ctx.node().children().last()));
            //         } else {
            //             uspan->log("Leaving right because ",(next_lbp==-1)?"it has no left binding power":"it is a discard type");
            //         }
            //     }
            //     ctx.index()--;

            //     uspan->log("After (index ",ctx.index(),"):\n"+node_to_string(ctx.root()));
            //     uspan->endline();
            // };
        }

        uint32_t scope_id = reg_id("scope");
        uint32_t type_scope_id = reg_id("type_scope");


        void place_node_in_scope(Node node, Node insc) {
            node.in_scope(insc);
            for(int i=0;i<node.children().length();i++) {
                place_node_in_scope(node.children()[i],insc);
            }
        }

        void init_stage_s() {
            s_handlers[rbrace_id] = [this](Context& ctx){
                ctx.result().removeAt(ctx.index());
                int i = ctx.index()-1;
                list<Node> gathered;
                while(i>=0) {
                    Node on = ctx.result().get(i);
                    Node was_on = ctx.root(); //Storing the root for cases where we want to notify once children are gathered
                    while(!on.children().empty()&&on.type()!=lbrace_id) {
                        was_on = on;
                        on = on.children().last(); //Descend to the found lbrace
                    }
                    if(on.type()!=lbrace_id&&!on.scopes().empty()) {
                        for(uint32_t i=0;i<on.scopes().length();i++) {
                            on = on.scopes()[i];
                            while(!on.children().empty()&&on.type()!=lbrace_id) {
                                was_on = on;
                                on = on.children().last(); //Descend to the found lbrace
                            }
                            if(on.type()==lbrace_id) break;
                        }
                    }
                    if(on.type()==lbrace_id) {
                        on.quals().push(copy_as_token(on));
                        on.quals().push(turn_into_token(ctx.node()));
                        on.type(scope_id); //Turn it into a scope and hand over the contents
                        on.x(-1.0f); on.y(-1.0f);
                        gathered.reverse();
                        for(auto g : gathered) on.children() << g;
                        
                        if((is_operator(was_on.type())&&was_on.type()!=equals_rangle_id)||was_on==ctx.root()) {
                            on.type(tscope_id);
                        } else {
                            for(uint32_t c=0;c<was_on.children().length();c++) { //Promote to a scope
                                if(was_on.children()[c].idx==on.idx) {
                                    Node newscope = was_on.children().take(c);
                                    was_on.scopes() << newscope;
                                    newscope.owner(was_on);
                                    newscope.name() = was_on.name().to_std();
                                    for(uint32_t n=0;n<newscope.children().length();n++){
                                    place_node_in_scope(newscope.children()[n],newscope);
                                    }
                                    break;
                                }
                            }
                        }
                        ctx.index(i);
                        break;
                    } else {
                        gathered << ctx.result().take(i);
                        i--;
                    }
                }
                if(i < 0) {
                    ctx.result().push(ctx.node()); //Return the rbrace to carry the error
                    print(red("rbrace:s_handler unmatched closing brace"));
                }
            };
            s_handlers[lbrace_id] = [this](Context& ctx){}; //Do nothing
            Handler sdiscard = [this](Context& ctx){}; //Do more nothing
            s_handlers[end_id] = sdiscard;
            s_handlers[comma_id] = sdiscard;
            s_handlers[comment_id] = sdiscard;

            s_handlers.default_function = [this](Context& ctx){
                if(!ctx.node().children().empty()) {
                    standard_direct_pass(ctx.node());
                }
                
                if(ctx.index()+1>=ctx.result().length()) return;

                Node right = ctx.result()[ctx.index()+1];
                if(right.type()==lbrace_id) {
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                }

            };
        }

        bool decode_integer(const std::string& name, int& result) {
            int base = 10;
            const char* begin = name.data();
            const char* end = begin + name.size();
            if(name.size() >= 2 && name[0]=='0') {
                if(name[1]=='x'||name[1]=='X') {
                    base = 16;
                    begin += 2;
                } else if(name[1]=='b'||name[1]=='B') {
                    base = 2;
                    begin += 2;
                }
            }
            if(base == 10) {
                auto [ptr, ec] = std::from_chars(begin,end,result,10);
                if(ec != std::errc{} || ptr != end) {
                    throw_error("Invalid integer literal: ",name);
                    return false;
                }
            } else {
                uint32_t bits = 0;
                auto [ptr, ec] = std::from_chars(begin,end,bits,base);
                if(ec != std::errc{} || ptr != end) {
                    throw_error("Invalid integer literal: ",name);
                    return false;
                }
                memcpy(&result,&bits,sizeof(bits));
            }
            return true;
        }

        void resolve_node_literal(Context& ctx, void* val, uint32_t tag) {
            standard_sub_process(ctx);
            ctx.node().type(literal_id);
            Value value = make_root_value(ctx,tag);
            ctx.node().value(value);
        }

        void init_literals() {
            value_printers[ptr_id] = [this](Context& ctx) {
                void* p = ctx.value().get(); 
                CHECK_ERROR("Error in Ptr printer");
                Ptr ptr = *(Ptr*)p;
                ctx.source(Ptr_to_string(ptr,ptr.cachelevel));
            };
            value_printers[float_id] = [](Context& ctx) {ctx.source(std::to_string(*(float*)ctx.value().get()));};
            value_printers[int_id] = [](Context& ctx) {void* p = ctx.value().get(); DEBUG_ONLY(if(ERROR_FLAG) {return;}) ctx.source(std::to_string(*(int*)p));};
            value_printers[char_id] = [](Context& ctx) {ctx.source(std::string(1,*(char*)ctx.value().get()));};
            value_printers[bool_id] = [](Context& ctx) {ctx.source((*(bool*)ctx.value().get()) ? "true" : "false");};
            value_printers[string_id] = [this](Context& ctx) {void* p = ctx.value().get(); DEBUG_ONLY(if(ERROR_FLAG) {return;}) ctx.source() = *(string*)p;};
            value_printers[node_id] = [this](Context& ctx) {ctx.source(node_to_string((Node&)(*(Ptr*)ctx.value().get())));};
            value_printers[value_id] = [this](Context& ctx) {ctx.source(value_info((Value&)(*(Ptr*)ctx.value().get())));};
            value_printers[context_id] = [this](Context& ctx) {Context context = (Context&)(*(Ptr*)ctx.value().get()); std::string src = context_trace_to_string(context); ctx.source(src);};
                
            t_handlers[ptr_id] = [this](Context& ctx) {
                Ptr p = string_to_Ptr(ctx.node().name().to_std());
                resolve_node_literal(ctx,(void*)&p,ptr_id);
            }; 

            t_handlers[float_id] = [this](Context& ctx) {
                float stof = std::stof(ctx.node().name().to_std());
                resolve_node_literal(ctx,(void*)&stof,float_id);
            }; 
    
            t_handlers[int_id] = [this](Context& ctx) {
                int i;
                if(!decode_integer(ctx.node().name().to_std(),i)) return;
                resolve_node_literal(ctx,(void*)&i,int_id);
            }; 
    
            t_handlers[bool_id] = [this](Context& ctx) {
                bool stob = ctx.node().name().to_std() == "true" ? true : false;
                resolve_node_literal(ctx,(void*)&stob,bool_id);
            }; 

            t_handlers[char_id] = [this](Context& ctx) {
                char stob = ctx.node().name()[0];
                resolve_node_literal(ctx,(void*)&stob,char_id);
            }; 
    
            t_handlers[string_id] = [this](Context& ctx) {
                Ptr ptr = ctx.node().name_ptr();
                resolve_node_literal(ctx,(void*)&ptr,string_id);
            }; 
        }

        //Scan for if this qual is the first one that's a type stamper (or rather, not a typeless)
        bool is_first_type_qual(Context& ctx) {
            for(uint32_t i=0;i<ctx.value().quals().length();i++){
                Node q = ctx.value().quals()[i];
                if(q==ctx.qual()) {
                    return true;
                } //v if it isn't a qual like static, hoisted, or global that doesn't imbue a type.
                if(qual_lookup.getOrDefault(q.type(),false)) return false;
            }
            return false;
        }

        Value resolve_keyword(Node node) {
            Value to_return = deadptr;
            if(keywords.hasKey(node.name().to_std())) {
                node.type(keywords.get(node.name().to_std()));
            }
            if(associated_values.hasKey(node.type())) {
                Value v = associated_values.get(node.type());
                if(is_owning(v)) {
                    to_return = make_empty_value(node);
                    to_return.copy(v,true);
                } else {
                    to_return = v;
                }
            }
            return to_return;
        }

        void resolve_identifier(Context& ctx) {
            Node node = ctx.node();
            
            Value decl_value = resolve_keyword(node);
            
            bool found_a_value = false;
            if(!is_live(decl_value)) {
                found_a_value = find_value_in_scope(ctx.node());
                if(found_a_value) {
                    decl_value = node.value();
                } else {
                    decl_value = make_root_value(node);
                }
            }
             
            int root_idx = -1;
            if(qual_lookup.hasKey(node.type())) {
                
                decl_value.quals() << node_to_basic_qual(node);
                node.quals() << copy_as_token(decl_value.quals().last(),node.x(),node.y(),node.z()); 
            
                for(uint32_t i=0;i<node.children().length();i++) {
                    Node c = node.children()[i];
                    if(c.type()!=identifier_id) {break;}
                    Value keyval = resolve_keyword(c); //Process forward and consume other qualifers

                    if(qual_lookup.hasKey(c.type())) {
                        decl_value.quals() << node_to_basic_qual(c);
                        node.quals() << copy_as_token(decl_value.quals().last(),c.x(),c.y(),c.z());
                        if(!qual_lookup.get(node.type())&&qual_lookup.get(c.type())) {
                                node.type(c.type());
                                if(is_live(keyval)) { //Figure out what to actually do with this keyval later when it isn't so late
                                    decl_value.type(keyval.type()); decl_value.size(keyval.size());
                                }
                        } //Adopt the type of the first typed qual we encounter
                    } else {
                        root_idx = i;
                        if(c.type()!=identifier_id) {
                            node.type(c.type());
                        }   
                        break;
                    }
                }
                if(root_idx!=-1) {
                    Node root = node.children()[root_idx];
                    node.name(root.name().to_std());
                    node.x(root.x());
                    node.y(root.y());
                    for(uint32_t i=root_idx+1;i<node.children().length();i++) {
                        Node c = node.children()[i];
                        resolve_keyword(c);
                        if(qual_lookup.hasKey(c.type())) {
                            node.quals() << node_to_basic_qual(c);
                            node.quals() << copy_as_token(node.quals().last(),c.x(),c.y(),c.z()); 
                        }
                    }
                    node.children(node.children().take(root_idx).children());
                }
            }
            
            if(node.scopes().empty()) { //Defer, the r_stage will do this later for scoped nodes
                standard_sub_process(ctx);
            }

            node.value(decl_value);
            if(keywords.hasKey(node.name().to_std())) {
                return;
            } //^ this is just a stopgap, the problem with firing quals on things like Ptr is that they hit the default handler and try to  process it as a literal
            //Either block subprocess when context has a qual or make those processers ideompotent
            fire_quals(ctx, decl_value);

            //[CHECK: lots of things, if values are created and binding right, how quals and builtins interact]

            bool has_scope = !node.scopes().empty();
            bool is_type = qual_lookup.getOrDefault(node.type(),false);
            
            if(has_scope) {
                node.scopes()[0].owner(node);
                node.scopes()[0].name(node.name().to_std());
                if(is_type) {
                    node.type(func_decl_id);
                    node.scopes()[0] = distribute_node(node.in_scope(),node.name().to_std(),node.scopes()[0],node.count_qual(hoisted_id));
                    declare_variable(node,node.value());
                    // node.value().type_scope(node.scopes()[0]); <- I don't belive the return value of functions should be descendable by that function, since the return is typically temporary
                    
                    //Currently set aside
                    if(node.in_scope().type()==type_scope_id) {
                        // std::string nname = node.name().to_std();
                        // bool has_opp = false;
                        // for(auto c : nname) {if(registered_opperators.getOrDefault(c,false)) {has_opp = true; break;}}
                        // if(!has_opp) {nname=".\""+nname+"\"";} 
                        // overload_type(node.in_scope().owner().value().type(),nname,method_call_id,node.value());

                        // Node star = make_node(star_id);
                        // Node type_term = make_node(identifier_id,node.in_scope().owner().name().to_std(),deadptr,node.scopes()[0]);
                        // Node id_term = make_node(identifier_id,"this",deadptr,node.scopes()[0]);
                        // star.children().push(type_term);
                        // star.children().push(id_term);
                        // node.children().insert(0,star);
                    }
                    for(int c=0;c<node.children().length();c++) {
                        place_node_in_scope(node.children()[c],node.scopes()[0]);
                    }
                } else if(ctx.root().type()!=dot_id) { //To stop scoped dot overloads from registering as type declerations
                    node.type(type_decl_id);
                    node.value(make_type_value(node.name().to_std(),0));
                    node.value(distribute_value(node.in_scope(),node.name().to_std(),node.value(), node.count_qual(hoisted_id)));
                    node.scopes()[0].type(type_scope_id);
                    _layout temp(add_template(node.value().type()));
                    layouts.put(node.value().type(),temp);
                    keywords.put(node.name().to_std(),node.value().type());
                    associated_values.put(node.value().type(),node.value());
                    r_handlers[to_prefix_id(node.value().type())] = [this](Context& ctx){
                        if(ctx.value().size()==0&&layouts.hasKey(ctx.value().type())) {
                            ctx.value().size(layouts.get(ctx.value().type()).total_size);
                        }
                    };
                    x_handlers[to_prefix_id(node.value().type())] = [this](Context& ctx){
                        if(ctx.node().type()==var_decl_id) {
                            if(is_live(ctx.value())&&is_first_type_qual(ctx)) {
                                ctx.value().data_col().push_default();
                                ctx.value().data_col().heterogenous = true;
                            }
                        }
                    }; 
                    value_printers[node.value().type()] = [this](Context& ctx){
                        ctx.source() = heterogenous_col_to_string(ctx.value().data_col());
                    };
                }
            } else {
                has_scope = find_node_in_scope(node); //To distinquish func_calls from object identifiers
                if(is_type) {
                    node.type(var_decl_id);
                    //Shadowing will need a pass later, better coordination with how distirbute value returns and such.
                    //A noted other issue beyond the duck typing collisions is that for loops are polluting sibling scopes
                    if(find_value_in_scope(node)) { //If this node was duck typed
                        if(node.value().type()==duck_id) {
                            node.value().copy(decl_value,false);
                        }   
                    } else {
                        if(node.in_scope().type()==type_scope_id) {
                            node.in_scope().value_table().put(node.name().to_std(), decl_value); //So we don't distribute into function bodies, we need to alias later via this, as it's per instance
                            layouts[node.in_scope().owner().value().type()].add_prop(node.value().type(),node.value().size(),node.name().to_std(),0,0,decl_value);
                        } else {
                            declare_variable(node,decl_value);
                        }
                    }
                } else if(has_scope) {
                    node.type(func_call_id);
                    node.value(node.scope().owner().value());
                    // find_value_in_scope(node); //Retrive our return value (could probably just do 'found_a_value' skips decl set...)
                    // if(is_live(node.value().type_scope()))
                    //     node.scopes()[0] = node.value().type_scope(); //Swap to the type scope
                    // if(!node->children.empty()) {
                    //     node->name.append("(");
                    //     for(auto c : node->children) {node->name.append(c->name+(c!=node->children.last()?",":")"));}
                    // }
                } else if(found_a_value) { //If we already had a value and nothing interesting happened to us, just chill
                    if(node.value().type()==function_id) {
                        node.type(lambda_call_id);
                    }
                } else {                                   
                    if(node.in_scope().value_table().hasKey("this")) { //The has check is so we don't inject this on the names of declared variables at the top
                        bool children_has_node = false;
                        for(int i=0;i<node.in_scope().children().length();i++){
                            if(node.in_scope().children()==node) {children_has_node=true; break;}
                        }

                        if(node.in_scope().owner().type()==func_decl_id&&!children_has_node) { //These are arguments in the function decleration, the children_has_node check is becuase the args are in the scope of the decleration but not actually in it's children list
                            
                        } else {
                            Node climb = node;
                            while(is_live(climb)&&climb.type()!=func_decl_id) { 
                                climb = climb.in_scope().owner();
                            }
                            if(is_live(climb)&&climb.type()==func_decl_id) { //Checking if this is a member of the method or not
                                if(climb.in_scope().value_table().hasKey(node.name().to_std())) {
                                    //node.value().copy(climb.in_scope().value_table().get(node.name().to_std()),true);

                                    //Currently set aside
                                    // Node accessor = make_node(dot_id);
                                    // place_node_in_scope(accessor,node.in_scope());
                                    // Node star = make_node(star_id);
                                    // Node this_node = make_node(identifier_id,"this",node.in_scope().value_table().get("this"),node.in_scope());
                                    // star.children().push(this_node);
                                    // accessor.children().push(star);
                                    // accessor.children().push(node);
                                    // ctx.result().removeAt(ctx.index()); ctx.result().insert(ctx.index(),accessor); 
                                    // process_node(ctx,star); //Because this won't get processed again like the scope children do, it's up to us to resolve it here
                                } else {
                                    //Just a plain identifer, not a member
                                }
                            } else {
                               //It isn't in a method, something gave it this as a glitch probably
                            }
                        }
                    } else if(node.type()==identifier_id) {
                        //No clue what this could be, duck type it
                        if(
                            (ctx.root().type()==arguments_id)||
                            (ctx.root().type()==equals_id&&ctx.root().children().length()>1&&ctx.root().children()[1]==node)) 
                        {
                            //print(yellow("DUCK EQUALS: "),node_to_string(ctx.root()));
                            node.type(var_decl_id);
                            decl_value.type(duck_id);
                            declare_variable(node,decl_value);
                        } else {
                            //print(magenta("NO  DUCK EQUALS: "),node_info(node));
                        }
                    }
                }
            }
        }

        bool is_node_opperator(Node n) {
            for(int i=0;i<n.name().length();i++) {
                if(registered_opperators[n.name().at(i)]) return true;
            }
            return false;
        }



        void standard_travel_walk(Node root) {
            Stage* old_stage = active_stage;
            if(!walk_handlers.default_function) {
                walk_handlers.default_function = [this](Context& ctx){standard_sub_process(ctx);};
            }
            start_stage(walk_handlers);
            standard_travel_pass(root);
            walk_handlers.handlers.clear();
            walk_handlers.default_function = nullptr;
            start_stage(old_stage);
        }

        void standard_direct_walk(Node root) {
            Stage* old_stage = active_stage;
            if(!walk_handlers.default_function) {
                walk_handlers.default_function = [this](Context& ctx){standard_sub_process(ctx);};
            }
            start_stage(walk_handlers);
            standard_direct_pass(root);
            walk_handlers.handlers.clear();
            walk_handlers.default_function = nullptr;
            start_stage(old_stage);
        }

        uint32_t derive_scope_hash(Node root) {
            uint32_t hash = 5381;
            walk_handlers.default_function = [this,&hash](Context& ctx){
                Col& name = ctx.node().name_col();
                for(uint32_t i = 0; i < name.length(); i++) {
                    hash = ((hash << 5) + hash) + *(uint8_t*)name.qget(i);
                }
                standard_sub_process(ctx);
            };
            standard_direct_walk(root);
            return mix32_final(hash);
        }


        inline void open_signature(std::string& signature) {
            if(!signature.empty()) {
                char d = signature.at(signature.length()-1);
                if(d!=','&&d!=';'&&d!='('&&d!=')'){signature+="-";}
            }
        }
        inline void continue_signature(Context& ctx, std::string& signature) {
            if(!ctx.node().children().empty()) {
                signature+="(";
                standard_sub_process(ctx);
                signature+=")";
            }
        }

        void overload_type(uint32_t type, const std::string& instr, uint32_t overload_to, Value value = deadptr) {
            float old_at_x = at_x; float old_at_y = at_y;
            at_x = 0.0f; at_y =0.0f;
            Node expr = tokenize(labels[type]+instr);
            at_x = old_at_x; at_y = old_at_y;

            Stage* old_stage = active_stage;
            start_stage(a_handlers);
            standard_direct_pass(expr);
            walk_handlers[identifier_id] = [this](Context& ctx) {
                standard_sub_process(ctx);
                ctx.node().type(labels_lookup.getOrDefault(ctx.node().name().to_std(),undefined_id));
            };
            walk_handlers[string_id] = [this](Context& ctx) {
                standard_sub_process(ctx);
                ctx.node().type(identifier_id);
            };
            standard_travel_walk(expr);
            std::string signature = "";
            walk_handlers.default_function = [this,&signature](Context& ctx) {
                open_signature(signature);
                signature+=labels[ctx.node().type()];
                continue_signature(ctx,signature);
            };
            // walk_handlers[arguments_id] = [this,&signature](Context& ctx) {
            //     standard_sub_process(ctx);
            // };
            walk_handlers[comma_id] = [this,&signature](Context& ctx) {signature+=",";};
            walk_handlers[dot_dot_dot_id] = [this,&signature](Context& ctx) {signature+="...";};
            walk_handlers[end_id] = [this,&signature](Context& ctx) {signature+=";";};
            walk_handlers[identifier_id] = [this,&signature](Context& ctx) {
                open_signature(signature);
                signature+="'"+ctx.node().name().to_std()+"'";
                continue_signature(ctx,signature);
            };
            standard_travel_walk(expr);
            start_stage(old_stage);
            registered_operator_ids[overload_to] = true;
            overloaded_operator_ids[overload_to] = true;
            
            ColColCol& subunit = resolve_to_subunit(expr);
            subunit.gen++;
            subunits.free.push(indexof_subunit(subunit.storage)); //<- Make a proper method later
            nuke_subunit(subunit);

            if(!layouts.hasKey(type)) {
                layouts.put(type,_layout(add_template(type)));
            }
            layouts.get(type).add_overload(signature,overload_to,value);
        }
        uint32_t overload_type(uint32_t type, const std::string& instr, const std::string& f, Value value = deadptr) {
            uint32_t id = reg_id(f);
            overload_type(type,instr,id,value);
            return id;
        }

        uint32_t overload_type(uint32_t type, const std::string& instr, const std::string& f, Value value, Handler xhandler) {
            uint32_t id = reg_id(f);
            overload_type(type,instr,id,value);
            x_handlers[id] = xhandler;
            return id;
        }

        uint32_t overload_type(uint32_t type, list<std::string> instrs, const std::string& f, Value value, Handler xhandler) {
            uint32_t id = reg_id(f);
            for(int i=0;i<instrs.length();i++) {
                overload_type(type,instrs[i],id,value);
            }
            x_handlers[id] = xhandler;
            return id;
        }

        void what_I_see(Context& ctx) {
            print(bold_str(ctx.node().name().to_std()),": I see my root is ",green(ctx.root().name().to_std()),", my value type is ",blue(labels[ctx.node().value().type()])," and to my left is ",yellow(is_live(ctx.left())?ctx.left().name().to_std():"nothing"));
        }

        map<uint32_t,bool> init_signature_transparent_ids(){
            map<uint32_t,bool> to_return;
            //to_return.put(group_id,true); to_return.put(tscope_id,true);
            to_return.put(property_id,true); 
            to_return.put(identifier_id,true); to_return.put(literal_id,true); 
            to_return.put(lambda_id,true); to_return.put(arguments_id,true);
            return to_return;
        }
        map<uint32_t,bool> signature_transparent_ids = init_signature_transparent_ids();
        inline bool is_signature_transparent(uint32_t type) {
            return signature_transparent_ids.getOrDefault(type,false);
        }

        list<std::string> derive_signatures(Node root) { 
            list<std::string> signatures;
            signatures << labels[root.type()]+"(";
            walk_handlers.default_function = [this,&signatures,&root](Context& ctx) {
                if(signatures.length()>=100) {return;} //<- SIGNATURE LIMIT, beacuse constructors can get chunky, may be a more permenant solution in the future, may not.
                if(ctx.node().type()!=arguments_id&&ctx.root().type()==lambda_id) return;
                list<std::string> next;
                for(int i=0;i<signatures.length();i++) {
                    std::string base = signatures[i];
                    std::string opened = base+(base.empty()||base.back()==','||base.back()==';'||base.back()=='('||base.back()==')'?"":"-");

                    bool is_not_left = ctx.root()!=root||ctx.index()>0;
                    if(is_not_left) {
                        if(ctx.node().type()==identifier_id) {
                            next << opened+"'"+ctx.node().name().to_std()+"'";
                        } else if(ctx.node().type()!=literal_id) {
                            next << opened+labels[ctx.node().type()];
                        }
                    } 
                    if(is_live(ctx.node().value())) {next << opened+labels[ctx.node().value().type()];} else {next<<opened+"UNDEFINED";}
                    if(is_not_left) {next << opened+"any";}
                }
                signatures = next;
                if(is_signature_transparent(ctx.node().type())&&!ctx.node().children().empty()) {
                    for(int i=0;i<signatures.length();i++) {signatures[i]+="(";}
                    standard_sub_process(ctx);
                    for(int i=0;i<signatures.length();i++) signatures[i]+=")";
                    for(int i=0;i<next.length();i++) {
                        signatures << next[i]+"(...)";
                    }
                }
                if(ctx.node().has_qual(comma_id)) {
                    for(int i=0;i<signatures.length();i++) signatures[i]+=",";
                }
                if(ctx.node().has_qual(end_id)) {
                    for(int i=0;i<signatures.length();i++) signatures[i]+=";";
                }
            };
            standard_travel_walk(root);
            for(int i=0;i<signatures.length();i++) {
                signatures[i]+=")";
            }
            CHECK_ERROR_VAL(signatures," error while deriving signatures for ",node_basic_info_with_children_and_position(root));
            return signatures;
        }
        
        void print_overloads(uint32_t type) {
            _layout& l = layouts.get(type);
            list<CCol*> overloads = l.overloads.allCells();
            for(int i=0;i<overloads.length();i++) {
                print((*(QString*)overloads[i]).to_std()," : ",labels[(*(type_and_value*)l.overloads[overloads[i]->index]).type]);
            }
        }

        bool resolve_overload(Node root) {
            CHECK_ERROR_VAL(false,"Attempted to resolve overloads while another error was flagged");

            uint32_t old_root_type = 0;
            if(!is_pure_operator(root.type())) {
                if(is_pure_operator(root.sub_type())) {
                    old_root_type = root.type();
                    root.type(root.sub_type());
                } else {
                    return false;
                }
            }
            if(root.children().length()==0||!is_live(root.left())||!is_live(root.left().value())) return false;
            if(!layouts.hasKey(root.left().value().type())) return false;

            // print("Resolving overload on: ",node_to_string(root));

            list<std::string> signatures = derive_signatures(root);

            CHECK_ERROR_VAL(false,"Erorr while deriving signatures for resolve overload");

            // for(int i=0;i<signatures.length();i++) {
            //     print(i,": ",signatures[i]);
            // }
            // print_overloads(root.left().value().type());

            _layout& l = layouts.get(root.left().value().type());
            for(int i=0;i<signatures.length();i++) {
                std::string signature = signatures[i];
                if(l.has_overload(signature)){
                    type_and_value tnv = l.get_overload(signature);
                    if(root.type()==tnv.type) {return false;}
                    if(old_root_type==tnv.type) {root.type(old_root_type); return false;}
                    if(!is_pure_operator(root.sub_type())) {
                        root.sub_type(root.type());
                    }
                    root.type(tnv.type);
                    if(is_live(tnv.value)) {
                        Value value = tnv.value;
                        if(value.type()!=0) {
                            Value copy = root.value();
                            if(!is_live(copy)) {
                                copy = make_root_value(root);
                                root.value(copy);  
                            }
                            if(copy!=root.left().value()) {
                                copy.copy(value,true);
                            }
                        } else {
                            // if(root.sub_type()==0) {
                            //     fire_quals(ctx,root.value());
                            // } 
                            root.value(make_root_value(root,root.left().value().sub_type(),root.left().value().sub_size()));
                        }
                        CHECK_ERROR_VAL(true,"Error while assigning the new value to root in resolve overload");
                    }
                    return true;
                }
            }

            if(root.type()==dot_id) {
                if(is_live(root.left())&&is_live(root.left().value())) {
                    uint32_t ltype = root.left().value().type();
                    if(layouts.hasKey(ltype)) {
                        _layout& l = layouts.get(ltype);
                        std::string prop = root.right().name().to_std();
                        if(l.label_to_index.hasKey(prop)) {
                            uint32_t index = l.label_to_index.get(prop);
                            if(is_live(l.ptrs[index])) { //If we were handed a full value just copy that over (why not just always use this though... mark for later)
                                root.value(make_value(root.left().value())); root.value().copy(l.ptrs[index],true);
                            } else {
                                root.value(make_value(root.left().value()));
                                root.value().type(l.tags[index]);
                                root.value().size(l.sizes[index]);
                                root.value().address(l.offsets[index]);
                                root.value().sub_type(l.subtags[index]);
                                root.value().sub_size(l.subsizes[index]);
                            }
                            return true;
                        } else {
                            // std::string error_str = "Layout of "+labels[ltype]+" does not have prop "+prop+" Signatures: ";
                            // for(int i=0;i<signatures.length();i++) {
                            //     error_str+="\n"+std::to_string(i)+": "+signatures[i];
                            // }
                            // throw_error(error_str);
                            print_overloads(ltype);
                            throw_error("Layout of "+labels[ltype]+" does not have prop "+prop);
                            return false;
                        }
                    } 
                }
            } else if(root.type()==method_call_id) { //Turn into a function call (revise later)
                // root.type(func_call_id);
                // Node amp = make_node(to_unary_id(amp_id));
                // amp.value(make_value(ptr_id,sizeof(Ptr)));
                // Node match_this = make_node(identifier_id,"match_this",root.children()[0].value(),root.in_scope());
                // amp.children().push(match_this);
                // process_node(amp); //Resolve this
                // node_col args = root.children()[1].children();
                // root.children(args);
                // root.children().insert(0,amp);
                // root.scopes().push(root.value().type_scope()); //<- REVIST THIS LATER! Type scope's meaning was changed to mean where a variable was declared, so this is going to be broken
                // sync_args(ctx);
                // root.value(root.value().type_scope().owner().value());
            }
            CHECK_ERROR_VAL(false,"An error occured while resolving overloads");
            return false;


        }

        inline bool resolve_overload(Context ctx, bool do_subprocess = true) {
            return resolve_overload(ctx.node());
        }

        void mark_and_skip(Context ctx) {
            for(int i=ctx.index();i>=0;i--) {
                ctx.result()[i].resolved(true);
            }
            ctx.index(ctx.result().length());
        }

        bool sync_child_value(Node node) {
            if(!is_live(node.value())) return false;
            if(is_live(node.value().data_ptr())) {
                Col& col = node.value().data_col();
                if(col.tag!=node.value().type()) {
                    node.value().type(col.tag);
                    node.value().size(col.element_size);
                    return true;
                }
            }
            return false;
        }
        void sync_value(Context ctx, Col* col = nullptr) {
            if(!is_live(ctx.node().value())) return;
            if(!col) {
                if(is_live(ctx.node().value().data_ptr())) {
                    col = &ctx.node().value().data_col();
                } else {
                    return;
                }
            }
            if(col->tag!=ctx.node().value().type()) {
                ctx.node().value().type(col->tag);
                ctx.node().value().size(col->element_size);
                if(resolve_overload(ctx.root())) {
                    mark_and_skip(ctx);
                }
            }
        }

        void sync_identifier(Context& ctx) {
            if(!is_live(ctx.node().value())||!is_live(ctx.node().value().data_ptr())) return;

            if(ctx.node().value().type() != ctx.node().sub_type()) {
                ctx.node().sub_type(ctx.node().value().type());
                if(resolve_overload(ctx.root())) {
                    mark_and_skip(ctx);
                }
            }


            // Col& col = ctx.node().value().data_col();
            // if(col.tag != ctx.node().sub_type()) {
            //     ctx.node().sub_type(col.tag);
            //     ctx.node().value().type(col.tag);
            //     ctx.node().value().size(col.element_size);
            //     if(resolve_overload(ctx.root())) {
            //         mark_and_skip(ctx);
            //     }
            // }
        }


        uint32_t static_qual = add_qual("static");
        uint32_t capture_id = make_tokenized_keyword("capture");
        bool capture_accepts_scope = register_accepts_scope_from_opp(capture_id);
        uint32_t new_capture_id = make_tokenized_keyword("new_capture");

        void bind_args(Node call, Node decl) {
            DEBUG_ONLY(if(call.children().length()!=decl.children().length()) {
                throw_error("Wrong number of arguments for function:\n",node_to_string(call),"\n",node_to_string(decl)); 
                return;
            })
            for(int i = 0; i < call.children().length(); i++) {
                Node arg = call.children()[i];
                if(arg.type()==equals_id||arg.sub_type()==equals_id||arg.type()==arguments_id) continue;
                Node param = decl.children()[i];
                Node assignment = make_node(call);
                assignment.type(equals_id);
                assignment.children().push(param);
                assignment.children().push(arg);
                call.children().col().set(i,(void*)&assignment);
            }
        }

        void sync_args(Context& ctx) {
            if(!ctx.node().scopes().empty()) {

                Node owner = ctx.node().scopes()[0].owner();
                if(owner.type()==lambda_id&&!owner.children().empty()&&owner.children()[0].type()==to_unary_id(amp_id)) {
                    //Special case for self refrenetial lambdas [&](){} which don't bind any arguments, until a more general solution can be found
                    return;
                }

                bind_args(ctx.node(),ctx.node().scopes()[0].owner());
            }
        }

        void gather_all_values_in_scope(value_col& subvals, Node scope) {
            for(int i=0;i<scope.children().length();i++) {
                Node c = scope.children()[i];
                if(does_type_accept_scope(c.type())) continue;
                if(is_live(c.value())) {
                    for(int n=0;n<subvals.length();n++) {
                        if(subvals.get(n)==c.value()) goto skipatom;
                    }
                    subvals.push(c.value());
                }
                skipatom:
                gather_all_values_in_scope(subvals,c);
            }
            for(int s=0;s<scope.scopes().length();s++) {
                Node subscope = scope.scopes()[s];
                if(!is_live(subscope.owner())||subscope.owner()==scope) {
                    gather_all_values_in_scope(subvals,subscope);
                }
            }
        }

        bool data_ptr_is_stackable(Ptr& p) {
           return resolve_to_pool(p).tag==stackpool_id;
        }

        bool value_is_descendable(Value sval, Node scope) {
            if(is_live(sval.type_scope())) { //Only variables with a type scope need to be analyzed, everything else is local and temporary
                if(is_live(sval.data_ptr())&&!sval.has_qual(static_qual)) { //Static values just stay where they are, they don't descend and ascend
                    Node climb = sval.type_scope().owner(); //Discern if the variable decleration is inside of this function decleration
                    while(is_live(climb)) { //Possibly break on another func decl, might cause confusion with closures, experiment with this later.
                        if(climb.scope()==scope) {
                           return true;
                        }
                        climb = climb.climb();
                    }
                }
            }
            return false;
        }

        //Add another row to each data column for function calls
        int descend_call_scope(Context& ctx, Node scope) {
            Value sv = scope.value();
            int loc = sv.loc()+1;
            sv.loc(loc);
            value_col subvals = sv.sub_values();
            if(subvals.empty()) {gather_all_values_in_scope(subvals,scope);}
            for(uint32_t i=0;i<subvals.length();i++) {
                Value sval = subvals.get(i); //Static values just stay where they are, they don't descend and ascend
                if(value_is_descendable(sval,scope)) {
                    Ptr& dataptr = sval.data_ptr();
                    if(data_ptr_is_stackable(dataptr)) {
                        Col& datacol = resolve_to_col(dataptr);
                        if(datacol.length()<=loc) {
                            datacol.push_default(); //Make space on the stack for this value by descending it's column
                        } 
                        dataptr.sidx = loc;
                    }
                }
            }
            return loc;
        }

        void ascend_call_scope(Node scope) {
            Value sv = scope.value();
            int loc = sv.loc()-1;
            sv.loc(loc);
            value_col subvals = sv.sub_values();
            for(int i=0;i<subvals.length();i++) {
                Value sval = subvals.get(i);
                if(value_is_descendable(sval,scope)) {
                    Ptr& newptr = sval.data_ptr();
                    if(!data_ptr_is_stackable(newptr)) continue;
                    newptr.sidx = loc;
                }
            }
        }

        void ascend_all_values(Node n, Node scope, list<Value>& ascended) {
            if(is_live(n.value())) {
                if(!ascended.has(n.value())&&value_is_descendable(n.value(),scope)) {
                    Ptr& dataptr = n.value().data_ptr();
                    if(data_ptr_is_stackable(dataptr)) {
                        if(dataptr.sidx>0) {
                            dataptr.sidx-=1;
                            ascended << n.value();
                        } else {
                            throw_error("Attempted to ascend a value that had never been descended: ",node_info(n));
                            return;
                        }
                    }
                }
            }
            for(uint32_t i=0;i<n.children().length();i++) {
                ascend_all_values(n.children()[i],scope,ascended);
            }
        }

        void call_func(Context& ctx, Node scope) {
            int stack_depth = descend_call_scope(ctx,scope);
            DEBUG_ONLY(if(stack_depth>500) {throw_error("Stack overflow on function call: ",node_info(ctx.node())); return;})
            for(uint32_t i=0;i<ctx.node().children().length();i++) {
                Node c = ctx.node().children()[i];
                list<Value> ascended;
                ascend_all_values(c.right(),scope,ascended);
                CHECK_ERROR("Error while ascending values");
                if(ascended.empty()||!ascended.has(c.left().value())) {
                    process_node(ctx,c);
                } else { //If we're assigning the same value back into itself we need to grab a version of it that's at the newely descended location and then take the ascended version and assign in from that.
                    process_node(ctx,c.left());
                    Value copyval = make_value(c.left().value());
                    copyval.copy(c.left().value(),false);
                    copyval.data_ptr().sidx+=1;
                    process_node(ctx,c.right());
                    assign(copyval,c.right().value());
                    recycle_value(copyval,false);
                }
                for(uint32_t j=0;j<ascended.length();j++) {
                    ascended[j].data_ptr().sidx+=1;
                }
            }
            CHECK_ERROR("ABORTING FUNCTION CALL BEFORE PASS");
            if(!standard_travel_pass(scope,ctx.sub())) { //If the return didn't already ascend
                ascend_call_scope(scope);
            }
        }

        void cleanup_value(Value v, bool recycle_data = true) {
            if(is_live(v)&&resolve_to_col(v).live) {
                for(int i=0;i<v.quals().length();i++) {
                    cleanup_node(v.quals()[i]);
                }
                recycle_column(v.quals_ptr());
                
                for(int i=0;i<v.sub_values().length();i++) {
                    cleanup_value(v.sub_values()[i]);
                }
                recycle_column(v.sub_values_ptr());
                
                if(recycle_data) {
                    recycle_column(v.data_ptr());
                }
                recycle_column(v);
            }
        }
    
        void cleanup_node(Node n) {
            if(is_live(n)&&resolve_to_col(n).live) {
                for(int i=0;i<n.children().length();i++) {
                    cleanup_node(n.children()[i]);
                }
                recycle_column(n.children_ptr());
                for(int i=0;i<n.scopes().length();i++) {
                    cleanup_node(n.scopes()[i]);
                }
                recycle_column(n.scopes_ptr());
                for(int i=0;i<n.quals().length();i++) {
                    cleanup_node(n.quals()[i]);
                }
                recycle_column(n.quals_ptr());
                recycle_column(n.name_ptr());

                if(is_live(n.value())) {
                    if(n.type()!=identifier_id) {
                        cleanup_value(n.value());
                    }
                }
                recycle_column(n.node_table_ptr());
                recycle_column(n.value_table_ptr());
                recycle_column(n.opt_str_ptr());
                recycle_column(n);
            }
        }
    
        map<uint64_t,std::function<void(void*, void*)>> data_coercion_handlers;
        void coerce_data(void* from, void* to, uint32_t from_type, uint32_t to_type) {
            DEBUG_ONLY(if(ERROR_FLAG) {return;})
            if(from_type==to_type) {memcpy(to, from, is_ptr_alias(from_type)?32:size_of(from_type));} //<- temporary kludge fix for pushes using nodes and values, still need to decide how their stored and sized
            else if(from_type==int_id && to_type==float_id) {
                int i = *(int*)from;
                float f = (float)i;
                memcpy(to, &f, sizeof(f));
            }
            else if(from_type==float_id && to_type==int_id) {
                float f = *(float*)from;
                int i = (int)f; //<- may need some extra error handeling in the future because this is narrowing.
                memcpy(to, &i, sizeof(i));
            } else if(is_ptr_alias(from_type)&&is_ptr_alias(to_type)) {
                memcpy(to, from, sizeof(Ptr));
            } else {
                uint64_t key = make_overload_key(from_type,to_type);
                if(data_coercion_handlers.hasKey(key)) {
                    data_coercion_handlers.get(key)(from,to);
                } else {
                    throw_error("No known conversion from ",labels[from_type]," to ",labels[to_type]);
                }
            }
        }




        bool resize_col(Ptr lp, uint32_t target_len) {
            if(!is_live(lp)) return false;
            Col& lcol = resolve_to_col(lp);
            uint32_t esize = lcol.element_size;
            if(esize>0) {
                if(lcol.length()<target_len) {lcol.QCol::push_default(esize*(target_len-lcol.length()));}
                if(lcol.length()>target_len){
                    QCol range = lcol.take_range(target_len,lcol.length());
                    if(is_mutable_ptr_alias(lcol.tag)) {
                        uint32_t rangelen = range.size/esize;
                        for(uint32_t i=0;i<rangelen;i++){
                            Ptr p = *(Ptr*)range.qget(i*esize);
                            if(is_owning(p)) {
                                recycle(p);
                            }
                        }
                    }
                }
            }
            return false;
        }
        // bool sync_cols(Ptr lp, Ptr rp, bool resize_allowed = true, bool ignore_lhs_on_stack = false) {
        //     if(!is_live(lp)) return false;
        //     if(!is_live(rp)) return false;
        //     Col& lcol = resolve_to_col(lp);
        //     Col& rcol = resolve_to_col(rp);
        //     bool lhs_on_stack = false;
        //     if(!ignore_lhs_on_stack) {lhs_on_stack = resolve_to_pool(lp).tag==stackpool_id;}
        //     if(lcol.element_size!=rcol.element_size) {
        //         if(lhs_on_stack&&lp.sidx>1) {
        //             throw_error("Attempted to resize a stack variable during recursion");
        //             return true;
        //         }
        //         uint32_t old_len = lcol.length();
        //         resize_col(lp,0);
        //         lcol.element_size = rcol.element_size;
        //         if(resize_allowed) {
        //             resize_col(lp,old_len);
        //         }
        //     }
        //     if(lcol.tag!=rcol.tag) {
        //         DEBUG_ONLY(if(lhs_on_stack&&lp.sidx>1) {print(yellow("WARNING: changing the tag of a stack variable during recursion"));});
        //         lcol.tag=rcol.tag;
        //     }
        //     uint32_t esize = lcol.element_size;
        //     if(resize_allowed&&esize>0) {
        //         uint32_t target_len = lp.sidx+1;
        //         if(lcol.length()<target_len) {lcol.QCol::push_default(esize*(target_len-lcol.length()));}
        //     }
        //     return false;
        // }

        bool sync_cols(Ptr lp, Ptr rp, bool resize_allowed = true, bool ignore_lhs_on_stack = false) {
            if(!is_live(lp)) return false;
            if(!is_live(rp)) return false;

            Col& rcol = resolve_to_col(rp);

            return sync_col(lp,rcol.tag,rcol.element_size,resize_allowed,ignore_lhs_on_stack);
        }

        bool sync_col(Ptr lp, uint32_t type, uint32_t esize, bool resize_allowed = true, bool ignore_lhs_on_stack = false) {
            if(!is_live(lp)) return false;
            Col& lcol = resolve_to_col(lp);
            bool lhs_on_stack = false;
            if(!ignore_lhs_on_stack) {lhs_on_stack = resolve_to_pool(lp).tag==stackpool_id;}

            bool type_changed = lcol.tag != type;
            bool size_changed = lcol.element_size != esize;

            bool reset_required = size_changed||(type_changed &&(is_mutable_ptr_alias(lcol.tag)||is_mutable_ptr_alias(type)));
                    
            if(reset_required) {
                if(lhs_on_stack&&lp.sidx>1) {
                    throw_error("Attempted to resize a stack variable during recursion");
                    return true;
                }
                uint32_t old_len = lcol.length();
                resize_col(lp,0);
                lcol.element_size = esize;
                if(resize_allowed) {
                    resize_col(lp,old_len);
                }
            }
            if(type_changed) {
                DEBUG_ONLY(if(lhs_on_stack&&lp.sidx>1) {print(yellow("WARNING: changing the tag of a stack variable during recursion"));});
                lcol.tag=type;
            }
            if(resize_allowed&&esize>0) {
                uint32_t target_len = lp.sidx+1;
                if(lcol.length()<target_len) {lcol.QCol::push_default(esize*(target_len-lcol.length()));}
            }
            return false;
        }

        map<uint32_t,bool> always_retypes_on_recursive_assign_lookup;
        bool register_retypes_on_recursive_assign(uint32_t type) {
            always_retypes_on_recursive_assign_lookup.put(type,true);
            return true;
        }

        //Assignment is a direct copy over for POD types, including Ptrs
        //For mutable types like strings or collections it will instead copy
        //Assign will retype ducks and undefineds.
        void assign(Ptr lp, Ptr rp, uint32_t lhs_tag = 0, uint32_t rhs_tag = 0) {
            if(resolve_to_col(rp).empty()) return; //No data to copy

            if(!is_live(lp)) return; //Normally caused by something being delcared but never used, and thus missed by the m pass
            DEBUG_ONLY(if(!is_live(rp)) {throw_error("right term of assign is invalid"); return;})
        
            bool is_retyping = false;
            if(lhs_tag==duck_id) {is_retyping = true;}
            Col& lcol = resolve_to_col(lp); if(lhs_tag==0) {lhs_tag=lcol.tag;} DEBUG_ONLY(if(lp.gen!=lcol.gen){throw_error("left term of assign ",Ptr_as_string(lp)," is stale while right term is ",Ptr_as_string(rp)); return;});
            if(lhs_tag==0||lhs_tag==duck_id) {is_retyping = true;}
            DEBUG_ONLY(if(!lcol.heterogenous&&!is_retyping&&lcol.length()>0&&lp.sidx>=lcol.length()) {throw_error("left term of assign ",Ptr_as_string(lp)," is out of bounds"); return;});
            Col& rcol = resolve_to_col(rp); if(rhs_tag==0) {rhs_tag=rcol.tag;} DEBUG_ONLY(if(rp.gen!=rcol.gen){throw_error("right term of assign ",Ptr_as_string(rp)," is stale"); return;}); DEBUG_ONLY(if(!rcol.heterogenous&&rp.sidx>=rcol.length()) {throw_error("right term of assign ",Ptr_as_string(rp)," is out of bounds"); return;});
            bool lhs_on_stack = resolve_to_pool(lp).tag==stackpool_id;

            if(is_mutable_ptr_alias(rhs_tag)&&!is_immutable_ptr_alias(lhs_tag)) {
                if(is_retyping) {
                    if(sync_cols(lp,rp)) {return;}
                    lhs_tag = resolve_to_col(lp).tag;
                } else {
                    if(!is_ptr_alias(lhs_tag)) {throw_error("A ",labels[rhs_tag]," can not be assigned into a ",labels[lhs_tag]," because a ",labels[lhs_tag]," is not a kind of Ptr"); return;}
                }
                Ptr rsub = *(Ptr*)resolve_ptr(rp);
                DEBUG_ONLY(if(!is_live(rsub)) {throw_error("right term of assign has a dead mutable Ptr"); return;});
                Col& rto = resolve_to_col(rsub);
                DEBUG_ONLY(if(rsub.gen!=rto.gen) {throw_error("right term of assign has a stale mutable Ptr"); return;});
                uint32_t rto_esize = rto.element_size;
                uint32_t rto_tag = rto.tag;
                Ptr ticket = deadptr;
                if(is_ptr_alias(lhs_tag)) {
                    ticket = *(Ptr*)resolve_ptr(lp);
                } 
                if(!is_live(ticket)) { //||!is_owning(ticket) <- removed this clause because it interfered with ctx_source and would interfere with other refrences, may be wrong logic, may need to be checked elsewhere
                    if(lhs_on_stack) {
                        ticket = Acorn::get_ticket(lp,getOrPutPool(resolve_to_subunit(lp),"Names"),rto_esize,rto_tag);
                    } else {
                        ticket = get_ticket(lp,rto_esize,rto_tag);
                    }
                    resolve_to_col(lp).set(lp.sidx,(void*)&ticket);
                }
                


                Col& from = resolve_to_col(rsub);
                Col& to = resolve_to_col(ticket);
                if(&from==&to) {return;}

                if(is_retyping && to.tag!=from.tag) {
                    if(sync_cols(ticket,rsub,false)) {
                        return;
                    }
                }

                if(is_mutable_ptr_alias(to.tag)&&is_mutable_ptr_alias(from.tag)) {
                    if(is_retyping&&to.tag!=from.tag) {to.tag=from.tag;}
                    uint32_t from_len = from.length();
                    if(to.length()<from_len) {
                        resize_col(ticket,from_len);
                    }

                    uint32_t arg_lhs_tag = always_retypes_on_recursive_assign_lookup.getOrDefault(to.tag,false)?duck_id:0;

                    for(uint32_t i=0;i<from_len;i++) {
                        ticket.sidx = i; rsub.sidx = i;
                        assign(ticket,rsub,arg_lhs_tag);
                        CHECK_ERROR("Error on recursive assign for index ",i);
                    }

                    resize_col(ticket,from_len);
                } else {

                    // if(is_mutable_ptr_alias(to.tag)) {
                    //     while(to.length()>0) {
                    //         Ptr popped;
                    //         to.pop(&popped);
                    //         if(is_owning(popped)) {
                    //             recycle(popped);
                    //         }
                    //     }   
                    // } else {
                    //     to.erase();
                    // }
                    if(is_mutable_ptr_alias(to.tag)) {
                        resize_col(ticket,0);
                    }
                    if(is_retyping) {
                        resize_col(ticket,from.length());
                        // to.resize(from.size);
                        memcpy(to.storage,from.storage,from.size);
                    } else {
                        resize_col(ticket,from.length());
                        // to.QCol::push_default(from.size);
                        for(uint32_t i=0;i<from.length();i++) {
                            coerce_data(from[i],to[i],from.tag,to.tag);
                            DEBUG_ONLY(if(ERROR_FLAG) {
                                print(red("Failed to coerce data on iteration "),i);
                                print("From ",Ptr_as_string(rsub),": ");
                                print_column(resolve_to_col(rsub));
                                print("To ",Ptr_as_string(ticket),": ");
                                print_column(resolve_to_col(ticket));
                                return;
                            })
                        }
                    }
                }
                resolve_to_col(ticket).cells = resolve_to_col(rsub).cells;
            } else {
                if(is_mutable_ptr_alias(lhs_tag)) {
                    Ptr popped = *(Ptr*)resolve_ptr(lp);
                    if(is_owning(popped)) {
                        recycle(popped);
                    }
                }
                if(is_retyping) {
                    if(sync_cols(lp,rp)) {return;}
                    lcol.set(lp.sidx,resolve_ptr(rp));
                } else {
                    coerce_data(resolve_ptr(rp),resolve_ptr(lp),rhs_tag,lhs_tag);
                    DEBUG_ONLY(if(ERROR_FLAG) {
                        print(red("Failed to coerce data from "),Ptr_as_string(rp),red(" to "),Ptr_as_string(lp));
                        print("From: ");
                        print_column(resolve_to_col(rp));
                        print("To: ");
                        print_column(resolve_to_col(lp));
                        return;
                    })
                }
            }
        }
        void assign(Value lv, Value rv) {
            assign(lv.data_ptr(),rv.data_ptr(),lv.type(),rv.type());
        }
        void assign(Node left, Node right) {
            Value rv = right.value();
            Value lv = left.value();
            bool numeric_mismatch = (lv.type()==float_id&&rv.type()==int_id);
            if(left.type()==to_decl_id(amp_id)) {
                left.value().data_ptr(right.value().data_ptr());
            } else if(left.type()==var_decl_id&&!is_mutable_ptr_alias(right.value().type())&&left.value().type()!=duck_id&&!numeric_mismatch) {
                left.set(right.get());
            } else {
                assign(lv,rv);
            }
        }

        void assign_range(Ptr lp, Ptr rp, uint32_t from, uint32_t to) {
            DEBUG_ONLY(if(from>to){throw_error("Invalid range ",from," to ",to," for assign range"); return;})
            Col& col = resolve_to_col(rp);
            uint32_t count = to-from;
            uint32_t esize = col.element_size;
            uint32_t tag = col.tag;        
            DEBUG_ONLY(if(to>col.length()){throw_error("Ending point ",to," out of bounds for assign range on col of length ",col.length()); return;})
            if(sync_cols(lp,rp,false)) return;
            resize_col(lp,count);
            if(is_mutable_ptr_alias(tag)) {
                for(uint32_t i=from;i<to;i++) {
                    rp.sidx = i;
                    lp.sidx = i-from;
                    assign(lp,rp);
                    CHECK_ERROR("Error during assign_range at index ",i);
                }
            } else if(count>0) {
                Col& output = resolve_to_col(lp);
                Col& input = resolve_to_col(rp);
                memcpy(output.storage,&input.storage[from*esize],count*esize);
            }
        }


        bool is_val_truthy(Value v) {
            if(!is_live(v)) {return false;}
            uint32_t type = v.type();
            if(v.size()==0) return false;
            if(type==bool_id) {return *(bool*)v.get()==true;}
            else if(is_ptr_alias(type)) {
                if(!is_live(*(Ptr*)v.get())) return false;
                if(is_mutable_ptr_alias(type)&&resolve_to_col(*(Ptr*)v.get()).empty()) return false;
                return true;
            } 
            else if(type==int_id) {return *(int*)v.get()!=0;}
            else if(type==float_id) {return *(float*)v.get()!=0.0f;}
            else if(type==char_id) {return *(char*)v.get()!='\0';}
            return false;
        }

        bool compare_data(void* from, void* to, uint32_t from_type, uint32_t to_type) {
            DEBUG_ONLY(if(ERROR_FLAG) {return false;})
            if(from_type==to_type) {return memcmp(to, from, is_ptr_alias(from_type)?32:size_of(from_type))==0;} //<- temporary kludge fix for pushes using nodes and values, still need to decide how their stored and sized
            else if(from_type==int_id && to_type==float_id) {
                return (double)*(int*)from == (double)*(float*)to;
            } else if(from_type==float_id && to_type==int_id) {
                return (double)*(float*)from == (double)*(int*)to;
            } else if(is_ptr_alias(from_type)&&is_ptr_alias(to_type)) {
                return *(Ptr*)to == *(Ptr*)from;
            } else {
                //Add extra overloadable slots in the future like for data coercion
                    // uint64_t key = make_overload_key(from_type,to_type);
                    // if(data_coercion_handlers.hasKey(key)) {
                    //     data_coercion_handlers.get(key)(from,to);
                    // } else {
                    //     throw_error("No known conversion from ",labels[from_type]," to ",labels[to_type]);
                    // }
            }
            return false;
        }
        bool compare(Ptr lp, Ptr rp, uint32_t lhs_tag = 0, uint32_t rhs_tag = 0, uint32_t* section_index = nullptr, uint32_t start_at = 0, uint32_t nth_of = 0, uint32_t* section_width = nullptr) {
            if(resolve_to_col(rp).empty()) return false; //No data to compare
            if(!is_live(lp)) return false; //Normally caused by something being delcared but never used, and thus missed by the m pass
            DEBUG_ONLY(if(!is_live(rp)) {throw_error("right term of compare is invalid"); return false;})
            Col& lcol = resolve_to_col(lp); if(lhs_tag==0) {lhs_tag=lcol.tag;} DEBUG_ONLY(if(lp.gen!=lcol.gen){throw_error("left term of compare is stale"); return false;});
            DEBUG_ONLY(if(!lcol.heterogenous&&lcol.length()>0&&lp.sidx>=lcol.length()) {throw_error("left term of compare is out of bounds"); return false;});
            Col& rcol = resolve_to_col(rp); if(rhs_tag==0) {rhs_tag=rcol.tag;} DEBUG_ONLY(if(rp.gen!=rcol.gen){throw_error("right term of compare is stale"); return false;}); DEBUG_ONLY(if(!rcol.heterogenous&&rp.sidx>=rcol.length()) {throw_error("right term of compare is out of bounds"); return false;});


            if(is_ptr_alias(lhs_tag)) {
                Ptr lsub = *(Ptr*)resolve_ptr(lp);
                Col& lsubcol = resolve_to_col(lsub);
                if(lsubcol.tag==rhs_tag) {
                    if(section_index) {
                        uint32_t len = lsubcol.length();
                        uint32_t remaining = nth_of;
                        for(uint32_t i=start_at;i<len;i++) {
                            lsub.sidx = i;
                            if(compare(lsub,rp,0,rhs_tag)) {
                                if(remaining==0) {
                                    *section_index = i;
                                    if(section_width) {*section_width = 1;}
                                    return true;
                                }
                                remaining--;
                            }
                        }
                    } else if(lsubcol.length()==1) {
                        return compare(lsub,rp,0,rhs_tag);
                        //return compare_data(resolve_ptr(lsub),resolve_ptr(rp),lsubcol.tag,rhs_tag);
                    }
                }
            }   

            if(is_ptr_alias(rhs_tag)&&is_ptr_alias(lhs_tag)) {
                Ptr lsub = *(Ptr*)resolve_ptr(lp);
                Ptr rsub = *(Ptr*)resolve_ptr(rp);
                if(is_mutable_ptr_alias(rhs_tag)&&is_mutable_ptr_alias(lhs_tag)) {
                    Col& rsubcol = resolve_to_col(rsub);
                    Col& lsubcol = resolve_to_col(lsub);
                    if(lsubcol.length()==rsubcol.length()&&start_at==0&&nth_of==0) {
                        for(uint32_t i=0;i<rsubcol.length();i++) {
                            lsub.sidx = i;
                            rsub.sidx = i;
                            if(!compare(lsub,rsub)) {
                                return false;
                            }
                        }
                        if(section_index) {*section_index = 0;}
                        if(section_width) {*section_width = rsubcol.length();}
                    } else if(section_index&&rsubcol.length()<lsubcol.length()) {
                        uint32_t llen = lsubcol.length();
                        uint32_t rlen = rsubcol.length();
                        if(rlen==0) return false;
                        for(uint32_t i=start_at;i<=llen-rlen;i++) {
                            bool section_matches = true;
                            for(uint32_t s=0;s<rlen;s++) {
                                lsub.sidx = i+s;
                                rsub.sidx = s;
                                if(!compare(lsub,rsub)) {
                                    section_matches = false;
                                    break;
                                }
                            }
                            if(section_matches) {
                                if(nth_of==0) {
                                    *section_index = i;
                                    if(section_width) {*section_width = rlen;}
                                    return true;
                                }
                                nth_of--;
                            }
                        }
                        return false;
                    } else {
                        return false;
                    }
                } else {
                    return lsub == rsub;
                }
            } else {
                return compare_data(resolve_ptr(lp),resolve_ptr(rp),lhs_tag,rhs_tag);
            }
            return true;
        }

        uint32_t find(Ptr lp, Ptr rp, uint32_t start_at = 0, uint32_t nth_of = 0, uint32_t* section_width = nullptr){
            if(!is_live(lp)) {throw_error("Can not find when left pointer is dead"); return UINT32_MAX;}
            if(!is_live(rp)) {throw_error("Can not find when right pointer is dead"); return UINT32_MAX;}
            uint32_t found_at = 0;
            bool found = compare(lp,rp,0,0,&found_at,start_at,nth_of,section_width);
            CHECK_ERROR_VAL(UINT32_MAX,"Failure during compare in find");
            return found ? found_at : UINT32_MAX;
        }




        Node instantiate_template_scope(Node call, Node decl, Context& ctx, bool args_already_synced = false) {
            Node new_scope = make_node(decl,decl.scopes()[0].type(), 0, decl.name().to_std());

            if(is_live(decl.scopes()[0].value())) {
                new_scope.value(make_value(decl.scopes()[0].value()));
                new_scope.value().copy(decl.scopes()[0].value(), true);
            }
            //new_scope.owner(call);
        
            for(int i = 0; i < decl.scopes()[0].quals().length(); i++) {
                new_scope.quals() << decl.scopes()[0].quals()[i];
            }
        
            map<uint32_t, Value> value_alias_table;
            map<uint32_t, Node> node_alias_table;

            Node puppet = make_node(decl);
            puppet.type(func_decl_id);
            puppet.value(decl.scopes()[0].value());
            puppet.scopes() << new_scope;
            new_scope.owner(puppet);
        
            Stage* oldstage = active_stage;
            start_stage(x_handlers); //Because we're trying to derive the value, this may not be the right long term solution though
            //This was a bit of an accident born from how things were working in Webcorn's standard_gather_from_scope
            //And an anomaly with FUNC_DECLs revelead when trying to make templating work
            if(args_already_synced) { //Because they've already been turned into the assignment form by sync_args
                for(int i = 0; i < decl.children().length(); i++) {
                    Node c = decl.children()[i];
                    //The puppet gets a copy of c[0], the variable decleration
                    Node puppet_arg = make_node(puppet);
                    deep_copy_node(puppet_arg, c, value_alias_table, node_alias_table);
                    puppet.children() << puppet_arg;
                    //print("Aliasing values|",c.value().idx," as values|",puppet.children()[i].value().idx);
                    //Alias c[0] to the puppet's copy, so we can re-call this instnatiation in the future with fresh args
                    value_alias_table.put(c.value().idx, puppet.children()[i].value());
                }
            } else {
                node_col decl_args = decl.children();
                for(int i=0;i<decl_args.length();i++) { //For lambdas and such where we have arguments within the children body
                    if(decl_args[i].type()==arguments_id){
                        for(int j=0;j<decl_args.length();j++) {
                            if(j!=i) {
                                Value newv = make_value(puppet.value());
                                deep_copy_value(newv,decl_args[j].value());
                                value_alias_table.put(decl_args[j].value().idx, newv);
                            }   
                        }
                        decl_args = decl_args[i].children(); 
                        break;
                    }
                } 
                for(int i = 0; i < call.children().length(); i++) { 
                    process_node(ctx, call.children()[i]);
                    if(i < decl_args.length()) {
                        value_alias_table.put(decl_args[i].value().idx, call.children()[i].value());
                    }
                }
            }

            active_stage = oldstage;
        
            for(int i = 0; i < decl.scopes()[0].children().length(); i++) {
                Node copy = make_node(decl);
                copy.in_scope(new_scope);
                deep_copy_node(copy, decl.scopes()[0].children()[i], value_alias_table, node_alias_table);
                new_scope.children() << copy;
            }
        
            return new_scope;
        }

        Node instantiate_function(Node func, Context& ctx){
            Node new_scope = make_node(func,func.scopes()[0].type(), 0, func.name().to_std());
            if(is_live(func.scopes()[0].value())) {
                new_scope.value(make_value(func.scopes()[0].value()));
                new_scope.value().copy(func.scopes()[0].value(), true);
            }
            for(int i = 0; i < func.scopes()[0].quals().length(); i++) {
                new_scope.quals() << func.scopes()[0].quals()[i];
            }
        
            map<uint32_t, Value> value_alias_table;
            map<uint32_t, Node> node_alias_table;
            
            Node puppet = make_node(func);
            puppet.type(func_decl_id);
            puppet.value(func.value());
            if(!puppet.value().sub_values().empty()) {
                value_alias_table[puppet.value().sub_values()[0].idx] = puppet.value().sub_values()[0];
            }
            puppet.scopes() << new_scope;
            new_scope.owner(puppet);

            node_col decl_args = func.children();
            int arguments_idx = -1;
            for(int i=0;i<decl_args.length();i++) {
                if(decl_args[i].type()==arguments_id) {
                    arguments_idx = i;
                    break;
                }
            }
            for(int i=0;i<decl_args.length();i++) {
                if(i==arguments_idx) continue;
                Node cap = decl_args[i];
                if(!is_live(cap.value())) continue;
                Node copy = make_node(puppet);
                deep_copy_node(copy,cap,value_alias_table,node_alias_table);
                puppet.children() << copy;
                value_alias_table[cap.value().idx] = puppet.children().last().value();
            }
            if(arguments_idx!=-1) {
                Node args_node = func.children()[arguments_idx];
                Node args_copy = make_node(puppet);
                deep_copy_node(args_copy,args_node,value_alias_table,node_alias_table);
                puppet.children() << args_copy;
                for(int i=0;i<args_node.children().length();i++) {
                    value_alias_table[args_node.children()[i].value().idx] = args_copy.children()[i].value();
                }
            }
        
            for(int i = 0; i < func.scopes()[0].children().length(); i++) {
                Node copy = make_node(puppet);
                copy.in_scope(new_scope);
                deep_copy_node(copy, func.scopes()[0].children()[i], value_alias_table, node_alias_table);
                new_scope.children() << copy;
            }
            return puppet;
        }

        void instantiate_template(Node call, Node decl, Context& ctx, bool args_already_synced = false) {
            Node new_scope = instantiate_template_scope(call, decl, ctx, args_already_synced);
            call.scopes_col().set(0, (void*)&new_scope);
            new_scope.owner(call);
        }

        // void instantiate_template(Node call, Node decl, Context& ctx, bool args_already_synced = false) {
        //     if(!call.scopes().empty()) {
        //         Node new_scope = make_node(decl.scopes()[0].type(), 0, decl.name().to_std());
        //         call.scopes_col().set(0,(void*)&new_scope);
                
        //         if(is_live(decl.scopes()[0].value())) {
        //             call.scopes()[0].value(make_value());
        //             call.scopes()[0].value().copy(decl.scopes()[0].value(),true);
        //         }
        //         call.scopes()[0].owner(call);
                
        //         for(int i = 0; i < decl.scopes()[0].quals().length(); i++) {
        //             call.scopes()[0].quals() << decl.scopes()[0].quals()[i];
        //         }

        //         map<uint32_t,Value> value_alias_table;
        //         map<uint32_t,Node> node_alias_table;
        
        //         Stage* oldstage = active_stage;
        //         start_stage(x_handlers); //Because we're trying to derive the value, this may not be the right long term solution though
        //         //This was a bit of an accident born from how things were working in Webcorn's standard_gather_from_scope
        //         //And an anomaly with FUNC_DECLs revelead when trying to make templating work
        //         if(args_already_synced) { //Because they've already been turned into the assignment form by sync_args
        //             for(int i = 0; i < call.children().length(); i++) {
        //                 Node c = call.children()[i];
        //                 process_node(ctx, c.children()[1]);
        //                 value_alias_table.put(c.children()[0].value().idx, c.children()[1].value());
        //             }
        //         } else {
        //             for(int i = 0; i < call.children().length(); i++) {
        //                 process_node(ctx, call.children()[i]);
        //                 if(i < decl.children().length()) {
        //                     value_alias_table.put(decl.children()[i].value().idx, call.children()[i].value());
        //                 }
        //             }
        //         }
        //         active_stage = oldstage;
        
        //         for(int i = 0; i < decl.scopes()[0].children().length(); i++) {
        //             Node copy = make_node();
        //             copy.in_scope(call.scopes()[0]);
        //             //print("Deep copying:\n",node_to_string(decl.scopes()[0].children()[i],2));
        //             deep_copy_node(copy, decl.scopes()[0].children()[i], value_alias_table, node_alias_table);
        //             //print("Deep copy done, copy:\n",node_to_string(copy,2));
        //             call.scopes()[0].children() << copy;
        //         }
        //     } else {
        //         print("CALL HAS NO SCOPE");
        //     }
        // }

        void m_stage_assignment_handler(Context& ctx) {
            standard_sub_process(ctx); //Not sure what to do with this yet
        };
        bool should_allocate_data(Value v) {
            if(resolve_to_col(v).empty()) {
                throw_error("Empty value at ",Ptr_as_string(v));
                return false;
            }
            return (is_live(v)&&!is_live(v.data_ptr())&&v.type()!=0);
        }
        bool should_recycle_data(Value v) {
            return (is_live(v)&&is_live(v.data_ptr())&&v.type()!=0);
        }

        std::string children_to_string(Context ctx) {
            std::string to_print = "";
            for(int i=0;i<ctx.node().children().length();i++) {
                Node c = ctx.node().children()[i];
                process_node(ctx,c);
                if(is_live(c.value())) {
                    to_print += value_as_string(c.value());
                } else {
                    print(red("compiler:children_to_string Can not print dead value: "));
                    print(node_to_string(c,1,0,1));
                    CHECK_ERROR_VAL(to_print,"crash during debug print");
                }
            }
            return to_print;
        }

        uint32_t print_id = add_function("print",[this](Context& ctx){ 
            print(children_to_string(ctx));
        },"void print(...)\n    used to output text, it will convert anything inside it into a string form before displaying.");
        uint32_t return_id = make_tokenized_keyword("return");
        uint32_t stageprint_id = add_function("stageprint",[this](Context& ctx){ 
            print("[",active_stage->label,"] ",children_to_string(ctx));
        });

        uint32_t true_id = add_function("true",[this](Context& ctx){
            bool t = true;
            ctx.node().value().set((void*)&t);
        },1,bool_id);
        uint32_t false_id = add_function("false",[this](Context& ctx){
            bool f = false;
            ctx.node().value().set((void*)&f);
        },1,bool_id);

        int CURSOR_FIRST = 100;
        int CURSOR_LAST  = -100;
        Ptr cursor_get(Context& ctx, int delta, bool is_unary) {
            uint32_t old_type = ctx.node().type();
            standard_sub_process(ctx);
            if(ctx.node().type()!=old_type) {standard_process(ctx); return deadptr;}
            Ptr p = (is_unary ? ctx.node().c0().value().data_ptr() : ctx.node().getPtr(0));
            if(delta==CURSOR_FIRST) {p.sidx=0;}
            else if(delta==CURSOR_LAST) {p.sidx=resolve_to_col(p).length()-1;}
            else if((delta<0&&(int)p.sidx+delta>=0)||(delta>0&&p.sidx+delta<resolve_to_col(p).length())) {p.sidx+=delta;}
            else {p = deadptr;}
            return p;
        };
        uint32_t amp_dash_id = add_binding_unary_token_combo("AMP_DASH",18,18,'&','-',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,true); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t group_dash_id = add_binding_unary_token_combo("GROUP_DASH",22,-1,'[','-',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,false); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t amp_plus_id = add_binding_unary_token_combo("AMP_PLUS",18,18,'&','+',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,true); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t group_plus_id = add_binding_unary_token_combo("GROUP_PLUS",22,-1,'[','+',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,false); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t amp_carat_id = add_binding_unary_token_combo("AMP_CARAT",18,18,'&','^',[this](Context& ctx){
            Ptr p = cursor_get(ctx,CURSOR_FIRST,true); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t group_carat_id = add_binding_unary_token_combo("GROUP_CARAT",22,-1,'[','^',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,CURSOR_FIRST,false); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);        
        uint32_t amp_dollar_id = add_binding_unary_token_combo("AMP_DOLLAR",18,18,'&','$',[this](Context& ctx){
            Ptr p = cursor_get(ctx,CURSOR_LAST,true); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t group_dollar_id = add_binding_unary_token_combo("GROUP_DOLLAR",22,-1,'[','$',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,CURSOR_LAST,false); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);        
        uint32_t amp_dash_dash_id = add_binding_unary_token_combo("AMP_DASH_DASH",18,18,'&','-','-',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-2,true); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t group_dash_dash_id = add_binding_unary_token_combo("GROUP_DASH_DASH",22,-1,'[','-','-',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-2,false); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t amp_plus_plus_id = add_binding_unary_token_combo("AMP_PLUS_PLUS",18,18,'&','+','+',[this](Context& ctx){
            Ptr p = cursor_get(ctx,2,true); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t group_plus_plus_id = add_binding_unary_token_combo("GROUP_PLUS_PLUS",22,-1,'[','+','+',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,2,false); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        
        uint32_t star_dash_id = add_binding_unary_token_combo("STAR_DASH",18,18,'*','-',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,true); ctx.node().value().data_ptr(p); sync_value(ctx);
        },0,duck_id);
        uint32_t star_plus_id = add_binding_unary_token_combo("STAR_PLUS",18,18,'*','+',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,true); ctx.node().value().data_ptr(p); sync_value(ctx);
        },0,duck_id);
        uint32_t star_carat_id = add_binding_unary_token_combo("STAR_CARAT",18,18,'*','^',[this](Context& ctx){
            Ptr p = cursor_get(ctx,CURSOR_FIRST,true); ctx.node().value().data_ptr(p); sync_value(ctx);
        },0,duck_id);
        uint32_t star_dollar_id = add_binding_unary_token_combo("STAR_DOLLAR",18,18,'*','$',[this](Context& ctx){
            Ptr p = cursor_get(ctx,CURSOR_LAST,true); ctx.node().value().data_ptr(p); sync_value(ctx);
        },0,duck_id);
        uint32_t star_dash_dash_id = add_binding_unary_token_combo("STAR_DASH_DASH",18,18,'*','-','-',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-2,true); ctx.node().value().data_ptr(p); sync_value(ctx);
        },0,duck_id);
        uint32_t star_plus_plus_id = add_binding_unary_token_combo("STAR_PLUS_PLUS",18,18,'*','+','+',[this](Context& ctx){
            Ptr p = cursor_get(ctx,2,true); ctx.node().value().data_ptr(p); sync_value(ctx);
        },0,duck_id);
        
        
        uint32_t query_plus_id = add_binding_unary_token_combo("QUERY_PLUS",18,18,'?','+',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t query_dash_id = add_binding_unary_token_combo("QUERY_DASH",18,18,'?','-',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t query_dash_dash_id = add_binding_unary_token_combo("QUERY_DASH_DASH",18,18,'?','-','-',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-2,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t query_plus_plus_id = add_binding_unary_token_combo("QUERY_PLUS_PLUS",18,18,'?','+','+',[this](Context& ctx){
            Ptr p = cursor_get(ctx,2,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t dash_dash_query_id = add_binding_unary_token_combo("DASH_DASH_QUERY",18,18,'-','-','?',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-2,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t plus_plus_query_id = add_binding_unary_token_combo("PLUS_PLUS_QUERY",18,18,'+','+','?',[this](Context& ctx){
            Ptr p = cursor_get(ctx,2,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t dash_query_id = add_binding_unary_token_combo("DASH_QUERY",18,18,'-','?',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        uint32_t plus_query_id = add_binding_unary_token_combo("PLUS_QUERY",18,18,'+','?',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,true); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);
        
        
        uint32_t group_query_plus_id = add_binding_unary_token_combo("GROUP_QUERY_PLUS",22,-1,'[','?','+',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,false); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);        
        uint32_t group_query_dash_id = add_binding_unary_token_combo("GROUP_QUERY_DASH",22,-1,'[','?','-',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,false); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);        
        uint32_t group_dash_query_id = add_binding_unary_token_combo("GROUP_DASH_QUERY",22,-1,'[','-','?',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-1,false); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);        
        uint32_t group_plus_query_id = add_binding_unary_token_combo("GROUP_PLUS_QUERY",22,-1,'[','+','?',']',[this](Context& ctx){
            Ptr p = cursor_get(ctx,1,false); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);        
        uint32_t group_query_dash_dash_id = add_binding_unary_token_combo("GROUP_QUERY_DASH_DASH",22,-1,'?','-','-','?',[this](Context& ctx){
            Ptr p = cursor_get(ctx,-2,false); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);        
        uint32_t group_query_plus_plus_id = add_binding_unary_token_combo("GROUP_QUERY_PLUS_PLUS",22,-1,'?','+','+','?',[this](Context& ctx){
            Ptr p = cursor_get(ctx,2,false); bool v = is_live(p); ctx.node().value().set((void*)&v);
        },sizeof(bool),bool_id);

        void tokenize_string_line(Context& ctx){
            Ptr nameptr = ctx.node().name();
            string name = nameptr;
            std::string full = name.to_std();
        
            size_t nl = full.rfind('\n');
            size_t start = (nl == std::string::npos) ? 0 : nl + 1;
            std::string raw = full.substr(start);
        
            std::string out;
            for(size_t i = 0; i < raw.size(); i++) {
                if(raw[i] == '\\' && i + 1 < raw.size()) {
                    char n = raw[++i];
                    switch(n) {
                        case 'n': out += '\n'; break;
                        case 't': out += '\t'; break;
                        case 'r': out += '\r'; break;
                        default:  out += n;    break;
                    }
                } else out += raw[i];
            }
        
            if(out != raw) {
                name.col().clear();
                name.push(full.substr(0, start) + out);
            }
        
            if(!raw.empty()) {
                float line_x = at_x - (float)raw.length();
                Node t = make_node(ctx.root(), string_id, 0, raw, line_x, at_y, at_z);
                t.mute(true);
                ctx.node().quals() << t;
            }
        }

        bool math_resolve_sub_process(Context& ctx) {
            if(is_live(ctx.node().value())&&ctx.node().value().type()!=0) return true;  
            standard_sub_process(ctx);
            resolve_overload(ctx);
            if(!is_live(ctx.node().value())) {
                Value lv = ctx.node().left().value();
                Value rv = ctx.node().right().value();
                CHECK_ERROR_VAL(true,"Error while getting children values");
                if((is_live(lv)&&lv.type()==float_id)||(is_live(rv)&&rv.type()==float_id)) {
                    ctx.node().value(make_root_value(ctx.node(),float_id,4));
                } else {
                    ctx.node().value(make_root_value(ctx.node(),lv.type(),lv.size()));
                }
            }
            return false;
        }
        inline float num_as_float(Value v){return v.type()==float_id ? *(float*)v.get() : (float)*(int*)v.get();}
        bool math_sub_process(Context& ctx) {
            Node node = ctx.node();
            uint32_t old_type = node.type();
            process_child(ctx,0);
            CHECK_ERROR_VAL(true,"compiler::math error while processing left operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}
            Node left = node.left();
            uint32_t lt = left.value().type();
            if(is_mutable_ptr_alias(lt)) {
                return true;
            }
            DEBUG_ONLY(if(lt!=int_id&&lt!=float_id) {throw_error("compiler::math left operand ",labels[lt]," is not int or float"); return true;})
        
            if(node.value().type()!=lt) node.value().retype(lt,4);
            node.value().set(node.get(0));
        
            process_child(ctx,1);
            CHECK_ERROR_VAL(true,"compiler::math error while processing right operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}
            Node right = node.right();
            uint32_t rt = right.value().type();
            DEBUG_ONLY(if(rt!=int_id&&rt!=float_id) {throw_error("compiler::math right operand ",labels[rt]," is not int or float"); return true;})
            if(lt==int_id&&rt==float_id) {
                float f = (float)*(int*)node.value().get();
                node.value().retype(float_id,4);
                node.value().set(&f);
            }
            return false;
        }
        bool compare_sub_process(Context& ctx, bool& use_float, float& lf, float& rf, int& li, int& ri) {
            Node node = ctx.node();
            uint32_t old_type = node.type();

            process_child(ctx,0);
            CHECK_ERROR_VAL(true,"compare: error processing left operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}

            Value lv = node.left().value();
            uint32_t lt = lv.type();
            if(lt!=int_id&&lt!=float_id) {throw_error("compare: left operand ",labels[lt]," is not int or float"); return true;}
            if(lt==float_id) lf = *(float*)lv.get();
            else             li = *(int*)lv.get();

            process_child(ctx,1);
            CHECK_ERROR_VAL(true,"compare: error processing right operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}

            Value rv = node.right().value();
            uint32_t rt = rv.type();
            if(rt!=int_id&&rt!=float_id) {throw_error("compare: right operand ",labels[rt]," is not int or float"); return true;}

            use_float = (lt==float_id||rt==float_id);
            if(use_float) {
                if(lt==int_id) lf = (float)li;
                rf = num_as_float(rv);
            } else {
                ri = *(int*)rv.get();
            }
            return false;
        }

        bool bitwise_resolve_subprocess(Context& ctx){
            if(is_live(ctx.node().value()) && ctx.node().value().type()!=0) {return true;}
            standard_sub_process(ctx);
            resolve_overload(ctx);
            if(!is_live(ctx.node().value())) {
                ctx.node().value(make_root_value(ctx.node(),int_id,4));
            }
            return false;
        }
        bool bitwise_subprocess(Context& ctx) {
            Node node = ctx.node();
            uint32_t old_type = node.type();
        
            process_child(ctx,0);
            CHECK_ERROR_VAL(true,"compiler::bitwise error while processing left operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}
        
            Value lv = node.left().value();
            bool left_int = is_live(lv)&&lv.type()==int_id;
            int left = left_int ? node.getInt(0) : 0;
        
            process_child(ctx,1);
            CHECK_ERROR_VAL(true,"compiler::bitwise error while processing right operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}
        
            Value rv = node.right().value();
            if(!left_int||!is_live(rv)||rv.type()!=int_id) {
                throw_error("compiler::bitwise operands must be integers");
                return true;
            }
        
            node.value().set((void*)&left);
            return false;
        }
        bool bitwise_assign_resolve_subprocess(Context& ctx) {
            if(is_live(ctx.node().value())&&ctx.node().value().type()!=0) return true;
            standard_sub_process(ctx);
            if(!resolve_overload(ctx)) {
                ctx.node().value(ctx.node().left().value());
            }
            return false;
        }
        bool bitwise_assign_subprocess(Context& ctx) {
            Node node = ctx.node();
            uint32_t old_type = node.type();
        
            process_child(ctx,0);
            CHECK_ERROR_VAL(true,"compiler::bitwise assign error while processing left operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}
        
            Value lv = node.left().value();
        
            process_child(ctx,1);
            CHECK_ERROR_VAL(true,"compiler::bitwise assign error while processing right operand");
            if(node.type()!=old_type) {standard_process(ctx); return true;}
        
            Value rv = node.right().value();
        
            if(!is_live(lv)||!is_live(rv)||lv.type()!=int_id||rv.type()!=int_id) {
                throw_error("compiler::bitwise assign operands must be integers");
                return true;
            }
        
            node.value(lv);
            return false;
        }

        uint32_t watched_qual = add_qual("watched");
        bool fire_watchers(Context& ctx, Node node) {
            bool saved_flag = ctx.flag();
            Node saved_qual = ctx.qual();
            ctx.flag(false);
            if(is_live(node.value())) {
                int at = node.value().find_qual(watched_qual);
                if(at!=-1)  {
                    Node qual = node.value().quals().get(at);
                    if(!qual.mute()) {
                        ctx.qual(qual);
                        standard_process(ctx,qual.type()+1);
                    }
                }
            }
            bool flag_result = ctx.flag();
            ctx.flag(saved_flag);
            ctx.qual(saved_qual);
            return flag_result;
        }

        void init() override {
            init_literals();
            init_tokenizer();
            init_stage_a();
            init_stage_s();

            register_type("int",int_id,4);
            register_type("float",float_id,4);
            register_type("bool",bool_id,1);
            register_type("char",char_id,1);
            register_type("string",string_id,sizeof(Ptr));
            register_type("Node",node_id,sizeof(Ptr));
            register_type("Value",value_id,sizeof(Ptr));
            register_type("Context",context_id,sizeof(Ptr));
            register_type("Ptr",ptr_id,sizeof(Ptr));

            register_type("Col",col_id,sizeof(Ptr));
            value_printers[col_id] = [this](Context& ctx){ctx.source(Ptr_as_string(*(Ptr*)ctx.value().get()));};
            register_type("ColCol",colcol_id,sizeof(Ptr));
            value_printers[colcol_id] = [this](Context& ctx){ctx.source(Ptr_as_string(*(Ptr*)ctx.value().get()));};
            register_type("ColColCol",colcolcol_id,sizeof(Ptr));
            value_printers[colcolcol_id] = [this](Context& ctx){ctx.source(Ptr_as_string(*(Ptr*)ctx.value().get()));};
            register_type("PtrColColCol",subunit_id,sizeof(Ptr));
            value_printers[subunit_id] = [this](Context& ctx){ctx.source(Ptr_as_string(*(Ptr*)ctx.value().get()));};

            register_type("func",function_id,sizeof(Ptr));
            value_printers[function_id] = [this](Context& ctx){ctx.source(Ptr_as_string(*(Ptr*)ctx.value().get()));};
            register_ptr_alias(function_id);
            register_type("duck",duck_id,0);
            value_printers[duck_id] = [this](Context& ctx){ctx.source()="QUACK!";};
            register_type("void",void_id,0);
            value_printers[void_id] = [this](Context& ctx){ctx.source()="void!";};

            register_type("Header",header_id,sizeof(Ptr));
            value_printers[header_id] = [this](Context& ctx){ctx.source(Ptr_as_string(*(Ptr*)ctx.value().get()));};

            register_type("Collection",collection_id,sizeof(Ptr));
            value_printers[collection_id] = [this](Context& ctx){
                ctx.source().col().clear(); 
                Ptr ptr = *(Ptr*)ctx.value().get();
                if(is_live(ptr)) {
                    ctx.source().push("["); 
                    Col& col = resolve_to_col(ptr); 
                    list<CCol*> allcells = col.allCells();
                    uint32_t c = 0;
                    for(uint32_t i=0;i<col.length();i++) {
                        if(i>0) {ctx.source().push(", ");}
                        ptr.sidx = i; 

                        if(c<allcells.length() && allcells[c]->index==i) {
                            CCol* cell = allcells[c++];
                            if(cell->tag==string_id) {
                                ctx.source().push("\""+escape_string(((QString&)*cell).to_std(),false,{'"'})+"\": ");
                            } else if(is_ptr_alias(cell->tag)) {
                                ctx.source().push(capture_ptr(*(Ptr*)cell->storage)+": ");
                            } else {
                                ctx.source().push(tag_to_str(cell->tag,cell->storage)+": ");
                            }
                        }

                        std::string asstring = value_as_string(ptr);
                        if(col.tag==string_id) {
                            asstring = "\""+escape_string(asstring,false,{'"'})+"\"";
                        }
                        ctx.source().push(asstring);
                    }
                    ctx.source().push("]");
                } else {
                    ctx.source().push("[X]");
                }
            };


            set_binding_powers(random_combo_id,8,9);

            t_handlers[identifier_id] = [this](Context& ctx){resolve_identifier(ctx);};
            t_handlers[equals_id] = [this](Context& ctx){standard_sub_process(ctx);};

            t_handlers.default_function = [this](Context& ctx){if(ctx.node().scopes().empty()) {standard_sub_process(ctx);}}; //Because resolving passes will already cover the sub process for scoped nodes
            r_handlers.default_function = [this](Context& ctx){standard_sub_process(ctx);};
            x_handlers.default_function = [this](Context& ctx){};
            x_handlers[0] = [this](Context& ctx){ //For roots and such
                standard_sub_process(ctx);
            };
            x_handlers[scope_id] = [this](Context& ctx){ //For scopes
                standard_sub_process(ctx);
            };

            help_handlers.default_function = [this](Context& ctx){
                invoke_in(x_handlers,ctx);
                if(help_handlers.has(ctx.node().type())) {
                    invoke_in(help_handlers,ctx);
                } else if(is_live(ctx.node().value())){
                    if(ctx.node().value().type()==string_id) {
                        std::string str = ctx.node().getString().to_std();
                        std::string fallback = "No help entry found for "+str;                    
                        resolve_help_message(ctx,help_messages.getOrDefault(str,fallback));
                    } else if(ctx.node().value().type()==int_id) {
                        uint32_t page = ctx.node().getInt();
                        std::string msg = "PAGE "+std::to_string(page)+":";
                        switch(page) {
                            case 0:
                                msg+="\n    help: try this out!";
                                msg+="\n    acorn: more about the memory model";
                            break;
                            default: msg=" INVALID PAGE";
                        }
                        resolve_help_message(ctx,msg);
                    } else {
                        resolve_help_message(ctx,"No help exists behaviour for following:\n"+node_to_string(ctx.node()));
                    }
                } else {
                    resolve_help_message(ctx,"No help exists behaviour for following:\n"+node_to_string(ctx.node()));
                }
            };
            add_help_message("help","Try calling help on diffrent things, you can also use strings for entries like this. Try help(0) to see a list.");
            add_help_message("acorn","The acorn memory model is based around columar memory called Cols adressed by Ptrs.");

            t_handlers[root_id] = [this](Context& ctx){
                if(is_live(ctx.node().node_table_ptr())) {
                    list<CCol*> node_cells = ctx.node().node_table().col().allCells();
                    for(int i=0;i<node_cells.length();i++) {
                        distribute_node(ctx.node(),((QString&)(*(node_cells[i]))).to_std(),ctx.node().node_table()[node_cells[i]->index],0);
                    }
                }
                if(is_live(ctx.node().value_table_ptr())) {
                    list<CCol*> value_cells = ctx.node().value_table().col().allCells();
                    for(int i=0;i<value_cells.length();i++) {
                        distribute_value(ctx.node(),((QString&)(*(value_cells[i]))).to_std(),ctx.node().value_table()[value_cells[i]->index],0);
                    }
                }
                standard_sub_process(ctx);
            };
            x_handlers[root_id] = [this](Context& ctx){standard_sub_process(ctx);};


            s_handlers[equals_rangle_id] = [this](Context& ctx){
                if(ctx.index()+1>=ctx.result().length()) return;
                Node right = ctx.result()[ctx.index()+1];
                if(right.type()==lbrace_id) {
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                } else if(is_live(right)) {
                    ctx.index()++;
                    process_node(ctx,right);
                    ctx.index()--;
                    Node newscope = make_node(ctx.node());
                    newscope.type(scope_id);
                    newscope.name() = ctx.node().name().to_std();
                    ctx.node().scopes() << newscope;
                    newscope.owner(ctx.node());
                    place_node_in_scope(right,newscope);
                    newscope.children() << ctx.result().take(ctx.index()+1);

                }
            };
            t_handlers[equals_rangle_id] = [this](Context& ctx){
                if(is_live(ctx.node().scope())) {
                    Node args = make_node(ctx.node());
                    args.type(arguments_id);
                    Node arg = ctx.node().left();
                    args.children().push(arg);
                    while(!arg.children().empty()) {
                        args.children().push(arg.children().take(0));
                    }
                    ctx.node().children().col().set(0,(void*)&args);
                    place_node_in_scope(args,ctx.node().scope());
                } else {
                    standard_sub_process(ctx);
                }
            };
            m_handlers[equals_rangle_id] = [this](Context& ctx){
                if(is_live(ctx.node().scope())) {
                   if(ctx.node().scope().children().length()==1) {
                        ctx.node().value(ctx.node().scope().children()[0].value());
                   }
                }
                m_handlers.default_function(ctx);
            };

            r_handlers[func_decl_id] = [this](Context& ctx) {
                fire_quals(ctx,ctx.node().value());
                Node scope = ctx.node().scopes()[0];
                if(!is_live(scope.value())) {
                    scope.value(make_value(ctx.node().value())); 
                    scope.value().loc(0); //Set location for stack depth
                }
            };
            x_handlers[func_decl_id] = [this](Context& ctx){
                fire_quals(ctx,ctx.node().value());
            };

            t_handlers[lambda_id] = [this](Context& ctx){
                if(is_live(ctx.node().scope())) {
                    ctx.node().value(make_root_value(ctx.root()));
                    ctx.node().value().retype(function_id,sizeof(Ptr));
                    Node scope = ctx.node().scope();
                    if(!is_live(scope.value())) {
                        scope.value(make_value(ctx.node().value())); 
                        scope.value().loc(0); //Set location for stack depth
                    }
                    place_node_in_scope(ctx.node().children().last(),scope);
                } else {
                    standard_sub_process(ctx);
                }
            };  
            r_handlers[group_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                // if(r_handlers.has(ctx.node().type())) {
                //     standard_process(ctx);
                // }
            };
            r_handlers[tscope_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
            };
            r_handlers[func_call_id] = [this](Context& ctx) {
                standard_sub_process(ctx);
                //:/
                fire_quals(ctx,ctx.node().value());
                sync_args(ctx);
                //instantiate_template(ctx.node(),ctx.node().value().type_scope().owner(),ctx);
            };
            r_handlers[lambda_call_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                fire_quals(ctx,ctx.node().value());
            };
            x_handlers[lambda_id] = [this](Context& ctx){
                if(is_live(ctx.node().value())) {
                    Node& puppet =  (Node&)ctx.node().getPtr();
                    CHECK_ERROR("Error while retriving puppet in lambda x handler, this lambda never had its storage allocated");
                    if(!ctx.node().children().empty()&&ctx.node().children()[0].type()==to_unary_id(amp_id)) {
                        puppet = ctx.node(); //For [&](){} type lambdas, instead of copying each time it just means direct refrence, like a statless template
                    } else {
                        if(!is_live(puppet)) {
                            puppet = instantiate_function(ctx.node(),ctx);
                            CHECK_ERROR("Error during instantiate_function with a dead puppet in lambda x handler");
                            if(puppet.children().length()>0) {
                                bind_args(ctx.node(),puppet);
                                CHECK_ERROR("Error while binding arguments in lambda x handler");
                            }
                        } else {
                            standard_sub_process(ctx);
                        }   
                    }
                }
            };
            x_handlers[lambda_call_id] = [this](Context& ctx) {
                if(ctx.node().has_qual(lparen_id)) {
                    Node func = ctx.node().getNode();
                    Value decl_val = func.value();
                    Node func_scope = func.scope();
                    if(!decl_val.sub_values().empty()) {
                        ctx.node().value(decl_val.sub_values()[0]);
                    }
                    if(ctx.node().scopes().empty()) { //We're a lambda being called for the first time
                        ctx.node().scopes() << func_scope;
                        if(!func.children().empty()) {
                            bind_args(ctx.node(),func.children().last());
                        }
                    } else {
                        ctx.node().scopes().col().set(0,(void*)&func_scope);
                    }
                } else {
                    return;
                }
                fire_quals(ctx,ctx.node().value());
                Node scope = ctx.node().scopes()[0];
                call_func(ctx,scope);
            };
            x_handlers[func_call_id] = [this](Context& ctx) {
                fire_quals(ctx,ctx.node().value());
                Node scope = ctx.node().scopes()[0];
                //print("Calling function");
                call_func(ctx,scope);
                //print("Call succeded");
            };


            t_handlers[return_id] = [this](Context& ctx){
                if(ctx.index()+1<ctx.result().length()) {
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                }
                standard_sub_process(ctx);
            };
            r_handlers[return_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                Node climb = ctx.node();
                while(is_live(climb)&&climb.type()!=func_decl_id&&climb.type()!=lambda_id&&climb.type()!=equals_rangle_id) { //WARNING: we need to make sure things like in blocks which also use returns are safe with this! 
                    //This might try to bind to some random function via climbing when it does this, so when metaprogramming becomes visible in the compielr, add gaurds.
                    climb = climb.in_scope().owner();
                }
                ctx.node().parent(climb);
                if(is_live(ctx.node().parent())) {
                    if(ctx.node().parent().type()==lambda_id) {
                        if(!ctx.node().children().empty()) {
                            ctx.node().value(make_value(ctx.root()));
                            ctx.node().value().copy(ctx.node().children()[0].value(),true);
                            ctx.node().parent().value().sub_values().push(ctx.node().value());
                        }
                    } else {
                        if(!is_live(ctx.node().parent().value())) {
                            ctx.node().parent().value(make_value(ctx.root()));
                            ctx.node().parent().value().copy(ctx.node().children()[0].value(),true);
                        }
                        ctx.node().value(ctx.node().parent().value());
                    }
                }
            };  
            x_handlers[return_id] = [this](Context& ctx){
                //uspan->log("BEFORE:\n",node_to_string(ctx.node()));
                standard_sub_process(ctx);
                //uspan->log("AFTER SUB PROCESS:\n",node_to_string(ctx.node()));
                if(is_live(ctx.node().parent())) {
                    if(!ctx.node().children().empty()) {
                        assign(ctx.node(),ctx.node().left());
                        CHECK_ERROR("Failed to return because assign failed");
                        //uspan->log("AFTER ASSIGN:\n",node_to_string(ctx.node()));
                    }
                    if(ctx.node().parent().type()!=equals_rangle_id) {
                        ascend_call_scope(ctx.node().parent().scopes()[0]);
                    }
                }
                //uspan->log("AFTER:\n",node_to_string(ctx.node()));
                ctx.state(1);
                return;
            };

            r_handlers[equals_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
            };
            x_handlers[equals_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}

                if(fire_watchers(ctx,ctx.node().left())) {return;}
                if(fire_watchers(ctx,ctx.node().right())) {return;}

                CHECK_ERROR("Attempted to execute equals while another error was flagged");
                assign(ctx.node().left(),ctx.node().right());
                if(sync_child_value(ctx.node().left())) {
                    resolve_overload(ctx.node());
                }
            };

            make_tokenized_keyword("any",any_id);
            make_tokenized_keyword("null",null_id);

            r_handlers[to_unary_id(bang_id)] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[to_unary_id(bang_id)] = [this](Context& ctx){
                standard_sub_process(ctx);
                bool b = !is_val_truthy(ctx.node().c0().value());
                ctx.node().value().set((void*)&b);
            };

            r_handlers[identifier_id] = [this](Context& ctx){
                standard_sub_process(ctx); //This may be why resolve_overload had a standard sub process in the first place, I think I forgot to include it here on identifer when I first wrote it!
                //So I just gave it to identifer and disabled the sub process on resolve overload.
                //:/
            };
            r_handlers[literal_id] = r_handlers[identifier_id];
            x_handlers[identifier_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                sync_identifier(ctx);
            };

            Handler discard = [this](Context& ctx){
                if(ctx.index()>0) {
                    ctx.result().get(ctx.index()-1).quals() << turn_into_token(ctx.result().take(ctx.index()));
                    ctx.index()--;
                } else if(is_live(ctx.root())) {
                    ctx.root().quals() << turn_into_token(ctx.result().take(ctx.index()));
                    if(!ctx.result().empty()) {
                        ctx.index()--;
                    }
                }
            };
            t_handlers[end_id] = discard;
            t_handlers[comma_id] = discard;
            t_handlers[comment_id] = discard;

            t_handlers[dash_rangle_id] = [this](Context& ctx){
                if(ctx.node().children().length()==2) {
                    Node star = make_node(ctx.root(),to_unary_id(star_id));
                    place_node_in_scope(star, ctx.node().in_scope());
                    star.children().push(ctx.node().left());
                    ctx.node().children().col().set(0,(void*)&star);
                    ctx.node().type(dot_id);
                    standard_process(ctx);
                } else {
                    standard_sub_process(ctx);
                }
            };

            r_handlers[dot_id] = [this](Context& ctx){
                if(ctx.node().right().type()!=identifier_id&&!is_operator(ctx.node().right().type())) { //Clear it if it's keyword to free up the namespace
                    ctx.node().right().type(identifier_id);
                    if(!is_live(ctx.node().right().value())) {
                        ctx.node().right().value(make_root_value(ctx));
                        ctx.node().right().value().type(0);
                    }
                    if(ctx.node().right().value().type()!=0) {
                        ctx.node().right().value().type(0);
                        ctx.node().right().value().size(0);
                        ctx.node().right().value().sub_type(0);
                        ctx.node().right().value().sub_size(0);
                    }
                }
                standard_sub_process(ctx);
                resolve_overload(ctx);
                // if(r_handlers.has(ctx.node().type())) {
                //     standard_process(ctx);
                // }
            };
            x_handlers[dot_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                if(ctx.node().type()!=dot_id) {standard_process(ctx); return;}
                Node left = ctx.node().children()[0];
                Node right = ctx.node().children()[1];
                Value value = ctx.node().value();

                if(right.type()==identifier_id&&is_live(value)) {
                    Ptr ptr = deadptr;
                    uint32_t rvt = left.value().type();
                    if(is_ptr_alias(rvt)) {
                        void* p = left.value().get();
                        DEBUG_ONLY(if(ERROR_FLAG) {return;});
                        ptr = *(Ptr*)p;
                    } else {
                        ptr = left.value().data_ptr();
                    }
                    ptr.sidx = value.address();
                    if(!right.children().empty()) { //This is a bit jank, I would prefer to find a way to get = working instead
                        if(resolve_to_col(ptr).heterogenous) {
                            resolve_to_col(ptr).qset(ptr.sidx,(void*)&right.children()[0].value().data_ptr(),right.children()[0].value().size());
                        } else {
                            resolve_to_col(ptr).set(ptr.sidx,(void*)&right.children()[0].value().data_ptr());
                        }
                    } else {
                        //if(is_assignment.getOrDefault(ctx.root().type(),false)&&is_live(ctx.left())) {
                            value.data_ptr(ptr); //Setting the data pointer itself
                        // } else {
                        //     value.set(resolve_ptr(ptr)); //Setting what the data_ptr points to
                        // }
                    }
                }
            };


            tokenizer_state_functions[quote_id] = [this](Context& ctx) {
                char c = ctx.source().at(ctx.index());

                if(ctx.node().quals().empty()) {
                    Node open_token = copy_as_token(ctx.node());
                    ctx.node().quals() << open_token;
                    ctx.node().type(string_id);
                    ctx.node().name().col().clear();
                    ctx.node().x(-1.0f); ctx.node().y(-1.0f);
                }

                if(c == '"') {
                    ctx.state(0);
                    Node closer = copy_as_token(ctx.node().quals()[0],at_x,at_y,at_z);
                    tokenize_string_line(ctx);
                    ctx.node().quals() << closer;
                } else if(c == '\\' && ctx.index()+1<ctx.source().length()) {
                    char next = ctx.source().at(ctx.index() + 1);
                    ctx.node().name().push(c);
                    ctx.node().name().push(next); 
                    at_x+=1.0f;
                    ctx.index()++;
                } else if(c == '\n') {
                    tokenize_string_line(ctx);
                    ctx.node().name().push("\n");
                    at_y += 1.0f;
                    at_x = -1.0f;
                } else {
                    ctx.node().name().push(c);
                }
            };

            //Add handeling as a single char later if we only ever iterate over one item, for now this is just another way to make strings (for TwigSnap)
            tokenizer_state_functions[single_quote_id] = [this](Context& ctx) {
                char c = ctx.source().at(ctx.index());

                if(ctx.node().quals().empty()) {
                    Node open_token = copy_as_token(ctx.node());
                    ctx.node().quals() << open_token;
                    ctx.node().type(string_id);
                    ctx.node().name().col().clear();
                }

                if(c == '\'') {
                    ctx.state(0);
                    Node closer = copy_as_token(ctx.node().quals()[0],at_x,at_y,at_z);
                    tokenize_string_line(ctx);
                    ctx.node().quals() << closer;
                    if(ctx.node().name().length()==1) {
                        ctx.node().type(char_id);
                    }
                } else if(c == '\\' && ctx.index()+1<ctx.source().length()) {
                    char next = ctx.source().at(ctx.index() + 1);
                    ctx.node().name().push(c);
                    ctx.node().name().push(next); 
                    at_x+=1.0f;
                    ctx.index()++;
                } else if(c == '\n') {
                    tokenize_string_line(ctx);
                    ctx.node().name().push("\n");
                    at_y += 1.0f;
                    at_x = -1.0f;
                } else {
                    ctx.node().name().push(c);
                }
            };
            tokenizer_state_functions[backtick_id] = [this](Context& ctx) {
                char c = ctx.source().at(ctx.index());

                if(ctx.node().quals().empty()) {
                    Node open_token = copy_as_token(ctx.node());
                    ctx.node().quals() << open_token;
                    ctx.node().type(string_id);
                    ctx.node().name().col().clear();
                }

                if(c == '`') {
                    ctx.state(0);
                    Node closer = copy_as_token(ctx.node().quals()[0],at_x,at_y,at_z);
                    tokenize_string_line(ctx);
                    ctx.node().quals() << closer;
                    if(ctx.node().name().length()==1) {
                        ctx.node().type(char_id);
                    }
                } else if(c == '\\' && ctx.index()+1<ctx.source().length()) {
                    char next = ctx.source().at(ctx.index() + 1);
                    ctx.node().name().push(c);
                    ctx.node().name().push(next); 
                    at_x+=1.0f;
                    ctx.index()++;
                } else if(c == '\n') {
                    tokenize_string_line(ctx);
                    ctx.node().name().push("\n");
                    at_y += 1.0f;
                    at_x = -1.0f;
                } else {
                    ctx.node().name().push(c);
                }
            };
            r_handlers[equals_equals_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[equals_equals_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                bool b = compare(ctx.node().left().value().data_ptr(),ctx.node().right().value().data_ptr(),ctx.node().left().value().type(),ctx.node().right().value().type());
                ctx.node().value().set((void*)&b);
            };

            r_handlers[equals_equals_equals_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[equals_equals_equals_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                uint32_t found_at = 0;
                bool b = compare(ctx.node().left().value().data_ptr(),ctx.node().right().value().data_ptr(),ctx.node().left().value().type(),ctx.node().right().value().type(),&found_at);
                ctx.node().value().set((void*)&b);
            };


            r_handlers[bang_equals_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[bang_equals_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                bool b = !compare(ctx.node().left().value().data_ptr(),ctx.node().right().value().data_ptr(),ctx.node().left().value().type(),ctx.node().right().value().type());
                ctx.node().value().set((void*)&b);
            };

            r_handlers[langle_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[langle_id] = [this](Context& ctx){
                bool uf; float lf,rf; int li,ri;
                if(compare_sub_process(ctx,uf,lf,rf,li,ri)) return;
                bool b = uf ? (lf<rf) : (li<ri);
                ctx.node().value().set((void*)&b);
            };

            r_handlers[rangle_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[rangle_id] = [this](Context& ctx){
                bool uf; float lf,rf; int li,ri;
                if(compare_sub_process(ctx,uf,lf,rf,li,ri)) return;
                bool b = uf ? (lf>rf) : (li>ri);
                ctx.node().value().set((void*)&b);
            };

            r_handlers[langle_equals_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[langle_equals_id] = [this](Context& ctx){
                bool uf; float lf,rf; int li,ri;
                if(compare_sub_process(ctx,uf,lf,rf,li,ri)) return;
                bool b = uf ? (lf<=rf) : (li<=ri);
                ctx.node().value().set((void*)&b);
            };

            r_handlers[rangle_equals_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            x_handlers[rangle_equals_id] = [this](Context& ctx){
                bool uf; float lf,rf; int li,ri;
                if(compare_sub_process(ctx,uf,lf,rf,li,ri)) return;
                bool b = uf ? (lf>=rf) : (li>=ri);
                ctx.node().value().set((void*)&b);
            };

            r_handlers[plus_id] = [this](Context& ctx){math_resolve_sub_process(ctx);};
            x_handlers[plus_id] = [this](Context& ctx){
                if(math_sub_process(ctx)) {
                    CHECK_ERROR("Failure in plus during math sub process");
                    if(is_mutable_ptr_alias(ctx.node().left().value().type())) {
                        uint32_t old_type = ctx.node().type();
                        process_child(ctx,1);
                        CHECK_ERROR("Failure while processing right term of plus with mutable YAPA lhs");
                        if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                        Ptr toptr = ctx.node().getPtr(0);
                        Col& to = resolve_to_col(toptr);
                        Ptr newtoptr = resolve_ticket(ctx.node(),to.element_size,to.tag);
                        assign(ctx.node().value(),ctx.node().left().value());
                        DEBUG_ONLY(if(newtoptr.gen!=resolve_to_col(newtoptr).gen){throw_error("Compiler:plus newptr ",Ptr_as_string(newtoptr)," became stale after intial assign"); return;});
                        CHECK_ERROR("Failure during intial assign for plus"); 
                        uint32_t rtype = ctx.node().right().value().type();
                        if(is_mutable_ptr_alias(rtype)&&resolve_to_col(newtoptr).tag!=rtype) {
                            Ptr fromptr = ctx.node().getPtr(1);
                            uint32_t from_len = resolve_to_col(fromptr).length();
                            for(uint32_t i=0;i<from_len;i++) {
                                newtoptr.sidx = resolve_to_col(newtoptr).length();
                                fromptr.sidx = i;
                                resolve_to_col(newtoptr).push_default();
                                assign(newtoptr,fromptr);
                                CHECK_ERROR("Failure during loop assign in plus to newptr ",Ptr_as_string(newtoptr)," at index ",i);
                            }
                        } else {
                            newtoptr.sidx = resolve_to_col(newtoptr).length();
                            resolve_to_col(newtoptr).push_default();
                            assign(newtoptr,ctx.node().right().value().data_ptr(),0,ctx.node().right().value().type());
                            CHECK_ERROR("Failure during assign in plus to newptr ",Ptr_as_string(newtoptr));
                        }
                    }
                    return;
                }
                if(ctx.node().value().type()==float_id) {
                    float& acc = *(float*)ctx.node().value().get();
                    acc += num_as_float(ctx.node().right().value());                  
                } else {
                    *(int*)ctx.node().value().get() += *(int*)ctx.node().right().get();
                }
            };
      
            r_handlers[plus_equals_id] = [this](Context& ctx){
                if(is_live(ctx.node().value())&&ctx.node().value().type()!=0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                ctx.node().value(ctx.node().left().value());
            };
            x_handlers[plus_equals_id] = [this](Context& ctx){
                if(math_sub_process(ctx)) {
                    CHECK_ERROR("Failure in plus equals during math sub process");
                    if(is_mutable_ptr_alias(ctx.node().left().value().type())) {
                        uint32_t old_type = ctx.node().type();
                        process_child(ctx,1);
                        CHECK_ERROR("Failure while processing right term of plus equals with mutable YAPA lhs");
                        if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                        ctx.node().value(ctx.node().left().value());
                        Ptr toptr = ctx.node().getPtr(0);
                        Col& to = resolve_to_col(toptr);
                        uint32_t rtype = ctx.node().right().value().type();
                        if(is_mutable_ptr_alias(rtype)&&resolve_to_col(toptr).tag!=rtype) {
                            Ptr fromptr = ctx.node().getPtr(1);
                            uint32_t from_len = resolve_to_col(fromptr).length();
                            for(uint32_t i=0;i<from_len;i++) {
                                toptr.sidx = resolve_to_col(toptr).length();
                                fromptr.sidx = i;
                                resolve_to_col(toptr).push_default();
                                assign(toptr,fromptr);
                            }
                        } else {
                            toptr.sidx = resolve_to_col(toptr).length();
                            resolve_to_col(toptr).push_default();
                            assign(toptr,ctx.node().right().value().data_ptr(),0,ctx.node().right().value().type());
                        }
                    }
                    return;
                }
                ctx.node().value(ctx.node().left().value());
                if(ctx.node().value().type()==float_id) {
                    float& acc = *(float*)ctx.node().value().get();
                    acc += num_as_float(ctx.node().right().value());                  
                } else {
                    *(int*)ctx.node().value().get() += *(int*)ctx.node().right().get();
                }
            };

            r_handlers[dash_id] = [this](Context& ctx){math_resolve_sub_process(ctx);};
            x_handlers[dash_id] = [this](Context& ctx){
                if(math_sub_process(ctx)) {return;}
                if(ctx.node().value().type()==float_id) {
                    float& acc = *(float*)ctx.node().value().get();
                    acc -= num_as_float(ctx.node().right().value());                  
                } else {
                    *(int*)ctx.node().value().get() -= *(int*)ctx.node().right().get();
                }
            };
            r_handlers[dash_equals_id] = [this](Context& ctx){
                if(is_live(ctx.node().value())&&ctx.node().value().type()!=0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                ctx.node().value(ctx.node().left().value());
            };
            x_handlers[dash_equals_id] = [this](Context& ctx){
                if(math_sub_process(ctx)) {return;}
                ctx.node().value(ctx.node().left().value());
                if(ctx.node().value().type()==float_id) {
                    float& acc = *(float*)ctx.node().value().get();
                    acc -= num_as_float(ctx.node().right().value());                  
                } else {
                    *(int*)ctx.node().value().get() -= *(int*)ctx.node().right().get();
                }
            };

            r_handlers[star_id] = [this](Context& ctx){math_resolve_sub_process(ctx);};
            x_handlers[star_id] = [this](Context& ctx){
                if(math_sub_process(ctx)) {return;}
                if(ctx.node().value().type()==float_id) {
                    float& acc = *(float*)ctx.node().value().get();
                    acc *= num_as_float(ctx.node().right().value());                  
                } else {
                    *(int*)ctx.node().value().get() *= *(int*)ctx.node().right().get();
                }
            };
            r_handlers[star_equals_id] = [this](Context& ctx){
                if(is_live(ctx.node().value())&&ctx.node().value().type()!=0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                ctx.node().value(ctx.node().left().value());
            };
            x_handlers[star_equals_id] = x_handlers[star_id];

            r_handlers[slash_id] = [this](Context& ctx){math_resolve_sub_process(ctx);};
            x_handlers[slash_id] = [this](Context& ctx){
                if(math_sub_process(ctx)) {return;}
                if(ctx.node().value().type()==float_id) {
                    float& acc = *(float*)ctx.node().value().get();
                    acc /= num_as_float(ctx.node().right().value());                  
                } else {
                    *(int*)ctx.node().value().get() /= *(int*)ctx.node().right().get();
                }
            };
            r_handlers[slash_equals_id] = [this](Context& ctx){
                if(is_live(ctx.node().value())&&ctx.node().value().type()!=0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                ctx.node().value(ctx.node().left().value());
            };
            x_handlers[slash_equals_id] = x_handlers[slash_id];

            r_handlers[percent_id] = [this](Context& ctx){
                if(is_live(ctx.node().value()) && ctx.node().value().type() != 0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),int_id,4));
            };
            x_handlers[percent_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                void* p1 = ctx.node().children()[0].value().get();
                void* p2 = ctx.node().children()[1].value().get();
                DEBUG_ONLY(if(ERROR_FLAG){return;})
                int result =      
                    *(int*)p1
                    %
                    *(int*)p2
                ;
                ctx.node().value().set((void*)&result);
            };

            r_handlers[to_unary_id(dash_id)] = [this](Context& ctx){
                if(is_live(ctx.node().value()) && ctx.node().value().type() != 0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) {
                    Value cv = ctx.node().children().empty() ? Value(deadptr) : ctx.node().c0().value();
                    if(is_live(cv)&&cv.type()==float_id) ctx.node().value(make_root_value(ctx.node(),float_id,4));
                    else                                  ctx.node().value(make_root_value(ctx.node(),int_id,4));
                }
            };
            x_handlers[to_unary_id(dash_id)] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                CHECK_ERROR("compiler::unarydash error processing operand");
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Value cv = ctx.node().c0().value();
                uint32_t ct = cv.type();
                if(ct==float_id) {
                    float neg = -(*(float*)cv.get());
                    if(ctx.node().value().type()!=float_id) ctx.node().value().retype(float_id,4);
                    ctx.node().value().set((void*)&neg);
                } else if(ct==int_id) {
                    int neg = -(*(int*)cv.get());
                    if(ctx.node().value().type()!=int_id) ctx.node().value().retype(int_id,4);
                    ctx.node().value().set((void*)&neg);
                } else {
                    throw_error("compiler::unarydash operand ",labels[ct]," is not int or float");
                }
            };

            uint32_t tilde_amp_id = add_binding_unary_token_combo("TILDE_AMP",18,18,'~','&');
            r_handlers[tilde_amp_id] = [this](Context& ctx){
                if(!is_live(ctx.node().value())) {
                    ctx.node().value(make_root_value(ctx.node(),node_id,sizeof(Ptr)));
                }
                else return;
                resolve_overload(ctx);
            };
            x_handlers[tilde_amp_id] = [this](Context& ctx){
                Node n = deadptr;
                if(is_live(ctx.node().c0().scope())) {
                    n = ctx.node().c0().scope().owner();
                }
                CHECK_ERROR("Error in tilde_amp");
                ctx.node().value().set((void*)&n);
            };


            x_handlers[plus_plus_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                uint32_t lt = ctx.node().left().value().type();
                if(lt==int_id) {
                    ctx.node().value(ctx.node().left().value());
                    ctx.node().getInt()++;
                } else if(lt==float_id) {
                    ctx.node().value(ctx.node().left().value());
                    ctx.node().getFloat()++;
                } else if(is_ptr_alias(lt)) {
                    Ptr& p = ctx.node().getPtr(0);
                    if(is_mutable_ptr_alias(lt)) {
                        resolve_to_col(p).push_default();
                    } else {
                        p.sidx+=1;
                    }
                }
            };
            x_handlers[dash_dash_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                uint32_t lt = ctx.node().left().value().type();
                if(lt==int_id) {
                    ctx.node().value(ctx.node().left().value());
                    ctx.node().getInt()--;
                } else if(lt==float_id) {
                    ctx.node().value(ctx.node().left().value());
                    ctx.node().getFloat()--;
                } else if(is_ptr_alias(lt)) {
                    Ptr& p = ctx.node().getPtr(0);
                    if(is_mutable_ptr_alias(lt)) {
                        Col& col = resolve_to_col(p);
                        if(col.length()==0) {
                            throw_error("Cannot decrement an empty mutable alias");
                            return;
                        }
                        if(is_ptr_alias(col.tag)) {
                            Ptr popped; 
                            col.pop(&popped);
                            if(is_owning(popped)) {
                                recycle(popped);
                            }
                        } else {
                            col.removeAt(col.length()-1);
                        }
                    } else {
                        p.sidx-=1;
                    }
                }
            };

            r_handlers[amp_amp_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                if(!is_live(ctx.node().value())) ctx.node().value(make_root_value(ctx.node(),bool_id,1));
            };
            r_handlers[pipe_pipe_id] = r_handlers[amp_amp_id];
            
            x_handlers[amp_amp_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                process_child(ctx, 0);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                bool left = is_val_truthy(ctx.node().c0().value());
                if(!left) {
                    ctx.node().value().set((void*)&left);
                    return;
                }
                process_child(ctx, 1);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                bool result = is_val_truthy(ctx.node().c1().value());
                ctx.node().value().set((void*)&result);
            };
            x_handlers[pipe_pipe_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                process_child(ctx, 0);
                CHECK_ERROR("Error processing left");
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                bool left = is_val_truthy(ctx.node().c0().value());
                if(left) {
                    ctx.node().value().set((void*)&left);
                    return;
                }
                process_child(ctx, 1);
                CHECK_ERROR("Error processing right");
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                bool result = is_val_truthy(ctx.node().c1().value());
                ctx.node().value().set((void*)&result);
            };


            r_handlers[amp_id] = [this](Context& ctx){bitwise_resolve_subprocess(ctx);};
            x_handlers[amp_id] = [this](Context& ctx){
                if(bitwise_subprocess(ctx)) return;
                ctx.node().getInt() &= ctx.node().getInt(1);
            };

            r_handlers[pipe_id] = [this](Context& ctx){bitwise_resolve_subprocess(ctx);};
            x_handlers[pipe_id] = [this](Context& ctx){
                if(bitwise_subprocess(ctx)) return;
                ctx.node().getInt() |= ctx.node().getInt(1);
            };
            
            r_handlers[caret_id] = [this](Context& ctx){bitwise_resolve_subprocess(ctx);};
            x_handlers[caret_id] = [this](Context& ctx){
                if(bitwise_subprocess(ctx)) return;
                ctx.node().getInt() ^= ctx.node().getInt(1);
            };

            r_handlers[langle_langle_id] = [this](Context& ctx){bitwise_resolve_subprocess(ctx);};
            x_handlers[langle_langle_id] = [this](Context& ctx){
                if(bitwise_subprocess(ctx)) return;
                int shift = ctx.node().getInt(1);
                if(shift<0||shift>=32) {
                    throw_error("compiler::bitwise invalid left shift count");
                    return;
                }
                uint32_t result = (uint32_t)ctx.node().getInt() << shift;
                ctx.node().value().set((void*)&result);
            };
            
            r_handlers[rangle_rangle_id] = [this](Context& ctx){bitwise_resolve_subprocess(ctx);};
            x_handlers[rangle_rangle_id] = [this](Context& ctx){
                if(bitwise_subprocess(ctx)) return;
                int shift = ctx.node().getInt(1);
                if(shift<0||shift>=32) {
                    throw_error("compiler::bitwise invalid right shift count");
                    return;
                }
                uint32_t bits = (uint32_t)ctx.node().getInt();
                uint32_t result = bits >> shift;
                if(shift>0&&(bits&0x80000000u)) {
                    result |= 0xffffffffu << (32-shift);
                }
                ctx.node().value().set((void*)&result);
            };

            r_handlers[to_unary_id(tilde_id)] = [this](Context& ctx){bitwise_resolve_subprocess(ctx);};
            x_handlers[to_unary_id(tilde_id)] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                process_child(ctx,0);
                CHECK_ERROR("compiler::bitwise error processing operand");
                if(ctx.node().type()!=old_type) {
                    standard_process(ctx);
                    return;
                }
            
                Value cv = ctx.node().c0().value();
                if(!is_live(cv)||cv.type()!=int_id) {
                    throw_error("compiler::bitwise NOT operand must be int");
                    return;
                }
            
                int result = ~ctx.node().getInt(0);
                ctx.node().value().set((void*)&result);
            };

            r_handlers[amp_equals_id] = [this](Context& ctx){bitwise_assign_resolve_subprocess(ctx);};
            x_handlers[amp_equals_id] = [this](Context& ctx){
                if(bitwise_assign_subprocess(ctx)) return;
                ctx.node().getInt() &= ctx.node().getInt(1);
            };

            r_handlers[pipe_equals_id] = [this](Context& ctx){bitwise_assign_resolve_subprocess(ctx);};
            x_handlers[pipe_equals_id] = [this](Context& ctx){
                if(bitwise_assign_subprocess(ctx)) return;
                ctx.node().getInt() |= ctx.node().getInt(1);
            };

            r_handlers[caret_equals_id] = [this](Context& ctx){bitwise_assign_resolve_subprocess(ctx);};
            x_handlers[caret_equals_id] = [this](Context& ctx){
                if(bitwise_assign_subprocess(ctx)) return;
                ctx.node().getInt() ^= ctx.node().getInt(1);
            };

            r_handlers[langle_langle_equals_id] = [this](Context& ctx){bitwise_assign_resolve_subprocess(ctx);};
            x_handlers[langle_langle_equals_id] = [this](Context& ctx){
                if(bitwise_assign_subprocess(ctx)) return;
                int shift = ctx.node().getInt(1);
                if(shift<0||shift>=32) {
                    throw_error("compiler::bitwise invalid left shift count");
                    return;
                }
                uint32_t result = (uint32_t)ctx.node().getInt() << shift;
                ctx.node().value().set((void*)&result);
            };
            
            r_handlers[rangle_rangle_equals_id] = [this](Context& ctx){bitwise_assign_resolve_subprocess(ctx);};
            x_handlers[rangle_rangle_equals_id] = [this](Context& ctx){
                if(bitwise_assign_subprocess(ctx)) return;
                int shift = ctx.node().getInt(1);
                if(shift<0||shift>=32) {
                    throw_error("compiler::bitwise invalid right shift count");
                    return;
                }
                uint32_t bits = (uint32_t)ctx.node().getInt();
                uint32_t result = bits >> shift;
                if(shift>0&&(bits&0x80000000u)) {
                    result |= 0xffffffffu << (32-shift);
                }
                ctx.node().value().set((void*)&result);
            };



            m_handlers.default_function = [this](Context& ctx){
                if(is_live(ctx.node().value())) {
                    if(should_allocate_data(ctx.node().value())) {
                        ctx.node().value().init_data();
                    }
                    CHECK_ERROR("Error while allocating data");
                    for(int i=ctx.node().children().length()-1;i>=0;i--) {
                        Node child = ctx.node().children()[i];
                        if(m_handlers.has(child.type())) {
                            process_node(ctx,child);
                        } else {
                            if(is_live(child.value())) {
                                if(should_allocate_data(child.value())) {
                                    child.value().init_data();
                                }
                                CHECK_ERROR("Error while allocating child data");
                            }
                            process_node(ctx,child);
                        }
                    }
                    #if !LOBOTOMIZE_M_STAGE
                    for(int i=ctx.node().children().length()-1;i>=0;i--) {
                        Node child = ctx.node().children()[i];
                        if(!m_handlers.has(child.type())) {
                            if(should_recycle_data(child.value())) {
                                recycle_column(child.value().data_ptr());
                            }
                        }
                    }
                    #endif
                } else {
                    backwards_sub_process(ctx);
                }
            };
            // m_handlers[var_decl_id] = [this](Context& ctx){
            //     #if !LOBOTOMIZE_M_STAGE
            //     if(should_recycle_data(ctx.node().value())) {
            //         recycle_column(ctx.node().value().data_ptr());
            //     }
            //     #endif
            // };
            // m_handlers[identifier_id] = [this](Context& ctx){
            //     if(should_allocate_data(ctx.node().value())) {
            //         allocate_data(ctx.node().value());
            //     }
            // };


            x_handlers[make_tokenized_keyword("as_data")] = [this](Context& ctx){
                Value rv = ctx.node().children()[0].value();
                ctx.node().value(make_value(rv,ptr_id));
                ctx.node().value().set((void*)&rv.data_ptr());
            };

            r_handlers[var_decl_id] = [this](Context& ctx){
                fire_quals(ctx,ctx.node().value());
            };
            r_handlers[to_unary_id(star_id)] = [this](Context& ctx){ //To get size data and such from the type
                standard_sub_process(ctx);
                if(is_live(ctx.node().value())) {
                    ctx.node().value().type(duck_id);
                    ctx.node().value().size(0);
                } else {
                    ctx.node().value(make_value(ctx.root(),duck_id,0));
                }
                resolve_overload(ctx);
            };


            r_handlers[to_decl_id(star_id)] = [this](Context& ctx){
                if(ctx.node().value().type()!=ptr_id) {
                    ctx.node().value().type(ptr_id);
                    ctx.node().value().size(sizeof(Ptr));
                    Node newnode = make_node(ctx.node(),ptr_id);
                    newnode.name() = "Ptr";
                    newnode.value(make_value(ctx.node().value(),ptr_id,sizeof(Ptr)));
                    newnode.in_scope(ctx.node().in_scope());
                    ctx.node().value().quals().insert(0,newnode);
                    fire_quals(ctx,ctx.node().value());
                    standard_sub_process(ctx);
                    resolve_overload(ctx);
                }
            };
            x_handlers[to_decl_id(star_id)] = [this](Context& ctx){
                if(!ctx.node().children().empty()) {
                    standard_sub_process(ctx);
                    Node child = ctx.node().children()[0];
                    Ptr p = *(Ptr*)child.value().get();
                    ctx.node().value().set((void*)&p);
                }
            };
            r_handlers[to_unary_id(amp_id)] = [this](Context& ctx){
                standard_sub_process(ctx);
                if(is_live(ctx.node().value())) {
                    ctx.node().value().type(ptr_id);
                    ctx.node().value().size(sizeof(Ptr));
                } else {
                    ctx.node().value(make_value(ctx.root(),ptr_id,sizeof(Ptr)));
                }
                resolve_overload(ctx);
                // if(ctx.node().children().length()!=1) return;
                // if(ctx.node().value().type()!=ptr_id) {
                //     ctx.node().value().type(ptr_id);
                //     ctx.node().value().size(sizeof(Ptr));
                //     ctx.node().value().quals().insert(0,make_node(ptr_id,"Ptr",make_value(ptr_id,sizeof(Ptr)),ctx.node().in_scope()));
                //     fire_quals(ctx,ctx.node().value());
                //     standard_sub_process(ctx);
                //     resolve_overload(ctx);
                // }
            };

            x_handlers[to_unary_id(amp_id)] = [this](Context& ctx){
                // if(ctx.node().children().length()!=1) return;
                standard_sub_process(ctx);
                Node child = ctx.node().children()[0];
                Ptr p = child.value().data_ptr();
                ctx.node().value().set((void*)&p);
            };
            x_handlers[to_unary_id(star_id)] = [this](Context& ctx){
                standard_sub_process(ctx);
                if(ctx.node().c0().value().size()!=sizeof(Ptr)) {throw_error("can't defrefrence because the node does not have storage for a Ptr"); return;}
                Ptr p = ctx.node().getPtr(0);
                CHECK_ERROR("Bad Ptr in unary star");
                ctx.node().value().data_ptr(p);
                if(is_live(p)) {
                    sync_value(ctx);
                }
            };


            x_handlers[var_decl_id] = [this](Context& ctx){
                fire_quals(ctx,ctx.node().value());
            };
            r_handlers[to_prefix_id(ptr_id)] = [this](Context& ctx){
                if(is_live(ctx.value())) {
                    if(ctx.value().quals().length()>1) {
                        uint32_t i = 0;
                        while(i<ctx.value().quals().length()) {
                            Node q = ctx.value().quals()[i];
                            if(q.type()==ptr_id&&i<ctx.value().quals().length()-1) {
                                Node left = ctx.value().quals()[i+1];
                                ctx.value().sub_type(left.type());
                                ctx.value().sub_size(size_of(left.type()));
                                break;
                            }
                            i++;
                        }
                    }
                }
            };
            r_handlers[to_prefix_id(collection_id)] = [this](Context& ctx){
                if(is_live(ctx.value())) {
                    if(ctx.value().quals().length()>1) {
                        uint32_t i = 0;
                        while(i<ctx.value().quals().length()) {
                            Node q = ctx.value().quals()[i];
                            if(q.type()==collection_id&&i<ctx.value().quals().length()-1) {
                                Node left = ctx.value().quals()[i+1];
                                ctx.value().sub_type(left.type());
                                ctx.value().sub_size(size_of(left.type()));
                                break;
                            }
                            i++;
                        }
                    }
                }
            };
            x_handlers[prefix_node_id] = [this](Context& ctx){
                if(is_live(ctx.value())&&is_first_type_qual(ctx)&&!is_live(ctx.value().data_ptr())) {
                    Node n = make_node(ctx.root());
                    ctx.node().value().init_data();
                    ctx.value().set((void*)&n);
                }
            };
            x_handlers[prefix_value_id] = [this](Context& ctx){
                if(is_live(ctx.value())&&is_first_type_qual(ctx)) {
                    Value v = make_value(ctx.root());
                    ctx.node().value().init_data();
                    ctx.value().set((void*)&v);
                }
            };
            x_handlers[prefix_context_id] = [this](Context& ctx){
                if(is_live(ctx.value())&&is_first_type_qual(ctx)) {
                    Context c = make_context(ctx);
                    ctx.node().value().init_data();
                    ctx.value().set((void*)&c);
                }
            };

            x_handlers[literal_id] = [this](Context& ctx){
                std::string name = ctx.node().name().to_std();
                uint32_t vtype = ctx.node().value().type();
                if(vtype==int_id) {
                    int i; if(!decode_integer(name,i)) {return;}
                    ctx.node().value().set((void*)&i);
                } else if(vtype==float_id) {
                    float f = std::stof(name); ctx.node().value().set((void*)&f);
                } else if(vtype==ptr_id) {
                    Ptr p = string_to_Ptr(name); 
                    if(p.cachelevel==3&&!p.cache) {p.cache = &types;} //Add fillins for other caches somehow later
                    ctx.node().value().set((void*)&p);
                } else if(vtype==string_id) {
                    resolve_string_ticket(ctx.node()) = name;
                } else if(vtype==bool_id) {
                    bool b = (name=="true"||name=="1");
                    ctx.node().value().set((void*)&b);
                } else if(vtype==char_id) {
                    char c = name.empty() ? '\0' : name[0];
                    ctx.node().value().set((void*)&c);
                } else if(vtype==null_id) { //For future use
                    Ptr dead = deadptr;
                    ctx.node().value().set((void*)&dead);
                } else {
                    throw_error("No way to handle value type ",labels[vtype],"!");
                }
                CHECK_ERROR("Failed to handle literal ",labels[vtype]," of name ",escape_string(name,true));
            };

            recompiling_handlers.default_function = [this](Context& ctx){
                if(ctx.flag()) {
                    standard_sub_process(ctx); //<- to allow special handlers to fire
                } else {
                    if(is_live(ctx.node().parent())) {
                        process_node(ctx,ctx.node().parent());
                    } else {
                        //Trigger recompile
                    }
                }
            };

            recompiling_handlers.default_function = [this](Context& ctx){
                if(is_live(ctx.node().parent())) {
                    standard_sub_process(ctx);
                    ctx.node().resolved(true);
                    process_node(ctx,ctx.node().parent());
                } else {
                    //Trigger recompile
                }
            };


            x_handlers[make_tokenized_keyword("root_name")] = [this](Context& ctx){
                if(ctx.node().children().empty()) {
                    ctx.node().value(make_value(ctx.root(),string_id));
                    ctx.node().value().set((void*)&ctx.root().name_ptr());
                } else {
                    ctx.root().name() = ctx.node().children()[0].name();
                }
            };
        }



        void test_compiler() {

            Node root = tokenize(readFile("GDSL/mixos-acorn/test.gld"));
            
                //dump_unit(true);
            uint32_t verbosity = (VRB_MODE_DEFAULT | VRB_QUAL_NODE_LONG) & ~(VRB_READABLE_CACHE);
            //print(navy("TOKENS:\n"),node_to_string(root,1,0,verbosity));
            start_logged_stage(a_handlers);
            standard_direct_pass(root);
            end_logged_stage();
            uspan->print_all();
            print(navy("ASSEMBLED:\n"),node_to_string(root,1,0,verbosity));
            return;
            
            for(int i=0;i<root.children().length();i++) {
                place_node_in_scope(root.children()[i],root);
            }
            
            start_logged_stage(s_handlers);
            standard_direct_pass(root);
            end_logged_stage();
                //dump_unit(false);
            start_logged_stage(t_handlers);
            standard_resolving_pass(root);
            end_logged_stage();
            print(navy("TYPED:\n"),node_to_string(root,1,0,verbosity));
            start_logged_stage(r_handlers);
            standard_resolving_pass(root);
            end_logged_stage();
            print(navy("RESOLVED:\n"),node_to_string(root,1,0,verbosity));
            start_logged_stage(m_handlers);
            memory_backwards_pass(root);
            end_logged_stage();
            
            start_logged_stage(x_handlers);
            standard_travel_pass(root);
            end_logged_stage();
            
            print(navy("EXECUTED:\n"),node_to_string(root,1,0,verbosity));
            dump_unit(true);
        }
    };
}