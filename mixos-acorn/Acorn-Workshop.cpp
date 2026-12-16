#include "../mixos-acorn/Acorn-Workshop.hpp"

namespace Acorn {
    
    void Workshop_Unit::sub_init() {


        t_handlers[new_capture_id] = [this](Context& ctx){
            ctx.node().value(make_root_value(ctx.node(),string_id,sizeof(Ptr)));
            if(ctx.node().scopes().empty()) { 
                standard_sub_process(ctx);
            } else {
                for(int i=0;i<ctx.node().children().length();i++) {
                    place_node_in_scope(ctx.node().children()[i],ctx.node().scopes()[0]);
                }
            }
        };
        x_handlers[new_capture_id] = [this](Context& ctx){
            if(!ctx.node().scopes().empty()&&ctx.node().scopes()[0].owner()!=ctx.node()) {
                ctx.node().scopes()[0].owner(ctx.node());
            }
            if(!ctx.node().scopes().empty()&&ctx.source().to_std()=="go") {
                ctx.source() = "";
                standard_travel_pass(ctx.node().scopes()[0],ctx);
            } else {
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                output = "run('"+Ptr_to_string(ctx.node(),ctx.node().cachelevel)+"'";
                std::function<void(Node)> eval_arg = [&](Node arg){                   
                    if(is_live(arg.value())){
                        uint32_t vtype = arg.value().type();
                        if(arg.type()==var_decl_id) {
                            output.push(",'[VAR]'");
                        } else if(vtype!=undefined_id&&vtype!=void_id) {
                            std::string asstr = "";
                            if(vtype==string_id) {asstr = string(*(Ptr*)arg.value().get()).to_std();}
                            else if(is_immutable_ptr_alias(vtype)) {asstr = capture_ptr(arg.value());}
                            else {asstr = value_as_string(arg.value());}

                            output.push(",'"+labels[vtype]+":"+asstr+"'");
                        }
                    }
                };
                for(int i=0;i<ctx.node().children().length();i++) {
                    Node arg = ctx.node().children()[i];
                    if(arg.type()==equals_id) {
                        eval_arg(arg.left());
                        eval_arg(arg.right());
                    } else{
                        eval_arg(arg);
                    }
                }
                output.push(")");
            }
        };

        add_function("label_to_type",[this](Context& ctx){
            standard_sub_process(ctx);
            int t = labels_lookup[ctx.node().getString(0).to_std()];
            ctx.node().value().set((void*)&t);
        },4,int_id);
        add_function("is_type_immutable_YAPA",[this](Context& ctx){
            standard_sub_process(ctx);
            bool b = is_immutable_ptr_alias(ctx.node().getInt(0));
            ctx.node().value().set((void*)&b);
        },1,bool_id);

        add_function("flagstuff",[this](Context& ctx){
            walk_handlers.default_function = [this](Context& ctx){
                standard_sub_process(ctx);
                if(is_live(ctx.node())) {
                    if(is_ptr_alias(ctx.node().value().type())) {
                        Ptr p = ctx.node().getPtr();
                        if(is_live(p)) {
                            if(resolve_to_subunit(p).storage!=resolve_to_subunit(ctx.node()).storage) {
                                print("FORIGEN: ",node_info(ctx.node()));
                            }
                        }
                    }
                }
            };
            standard_travel_walk(ctx.node().scope());
        });

        add_function("this",[this](Context& ctx){
            if(is_live(ctx.sub())) {
                ctx.node().value(ctx.sub().node().left().value());
                sync_identifier(ctx);
            }
        });
        add_function("fill_capture",[this](Context& ctx){
            standard_sub_process(ctx);
            string output = resolve_string_ticket(ctx.node());
            std::string result = ctx.node().getString(0).to_std(); //<- the run fragment
            for(int i=1;i<ctx.node().children().length();i++) {
                std::string part = ctx.node().getString(i).to_std();
                size_t at = result.find(",,");
                if(at == std::string::npos) {
                    throw_error("fill_capture: not enough empty capture slots");
                    return;
                }
                result.insert(at + 1, part);
            }
            output = result;
        },sizeof(Ptr),string_id);

        add_function("is_type_opperator",[this](Context& ctx){
            standard_sub_process(ctx);
            bool b = is_operator(ctx.node().getInt(0));
            ctx.node().value().set((void*)&b);
        },1,bool_id);
        add_function("escape_value",[this](Context& ctx){
            standard_sub_process(ctx);
            Value val = ctx.node().c0().value();
            ctx.node().value().set((void*)&val);
        },sizeof(Ptr),value_id);

        x_handlers[to_prefix_id(watched_qual)] = [this](Context& ctx){
            if(ctx.node().type()==var_decl_id) {
                if(is_live(ctx.qual().children())) {
                    ctx.qual().children().clear();
                }
            } else {
                if(is_live(ctx.qual().children())) {
                    for(uint32_t i=0;i<ctx.qual().children().length();i++) {
                        standard_travel_pass(ctx.qual().children()[i],ctx);
                    }
                }
            }
        };
        add_function("add_watcher",[this](Context& ctx){
            standard_sub_process(ctx);
            if(!is_live(ctx.node().scope())) {
                throw_error("workshop::add_watcher add_wacher requires a scope for its behaviour");
                return;
            }
            int at = ctx.node().c0().value().find_qual(watched_qual);
            Node q = deadptr;
            if(at==-1)  {
                q = make_empty_node(ctx.node());
                q.type(watched_qual);
                q.children_ptr(duplicate_col(ctx.node().children_ptr()));
                ctx.node().c0().value().quals().push(q);
            } else {
                q = ctx.node().c0().value().quals().get(at);
            }
            Node myscope = ctx.node().scope();
            myscope.make_weak();
            q.children().push(myscope);
        });
        add_function("clear_watchers",[this](Context& ctx){
            standard_sub_process(ctx);
            int at = ctx.node().c0().value().find_qual(watched_qual);
            if(at!=-1)  {
                ctx.node().c0().value().quals().get(at).children().clear();
            }
        });
        add_function("poke",[this](Context& ctx){
            standard_sub_process(ctx);
            fire_quals(ctx,ctx.node().children()[0].value());
        });

        add_function("add_help_message",[this](Context& ctx){
            standard_sub_process(ctx);
            add_help_message(ctx.node().getString(0).to_std(),ctx.node().getString(1).to_std());
        },"void add_help_message(string lookup, string message)\n   adds a help message accessible via help(lookup)");
        add_function("resolve_help_message",[this](Context& ctx){
            standard_sub_process(ctx);
            resolve_help_message(ctx,ctx.node().getString(0).to_std());
        },"void resolve_help_message(string message)\n  prints or puts the help message into source depending on how things are configured");

        add_function("make_weak",[this](Context& ctx){
            standard_sub_process(ctx);
            ctx.node().value().type(ctx.node().c0().value().type());
            if(is_ptr_alias(ctx.node().value().type())) {
                Ptr p = ctx.node().getPtr(0);
                p.make_weak();
                ctx.node().value().set((void*)&p);
                sync_value(ctx);
            } else {
                throw_error("Can not weaken a type ",labels[ctx.node().value().type()]," that is not a Ptr");
            }
        },sizeof(Ptr),ptr_id);
        add_function("make_owning",[this](Context& ctx){
            standard_sub_process(ctx);
            ctx.node().value().type(ctx.node().c0().value().type());
            if(is_ptr_alias(ctx.node().value().type())) {
                Ptr p = ctx.node().getPtr(0);
                p.make_owning();
                ctx.node().value().set((void*)&p);
                sync_value(ctx);
            } else {
                throw_error("Can not make owning a type ",labels[ctx.node().value().type()]," that is not a Ptr");
            }
        },sizeof(Ptr),ptr_id);

        value_printers[tobject_id] = [this](Context& ctx){
            ctx.source().col().clear(); 
            Ptr ptr = *(Ptr*)ctx.value().get();
            if(is_live(ptr)) {
                ctx.source().push("{"); 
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
                    
                    Ptr subp = *(Ptr*)resolve_ptr(ptr);
                    std::string asstring = value_as_string(subp);
                    if(resolve_to_col(subp).tag==string_id) {
                        asstring = "\""+escape_string(asstring,false,{'"'})+"\"";
                    }
                    ctx.source().push(asstring);
                }
                ctx.source().push("}");
            } else {
                ctx.source().push("{X}");
            }
        };
        add_function("escape_string_and_quote",[this](Context& ctx){
            resolve_string_ticket(ctx.node()) = "\""+escape_string(children_to_string(ctx),false,{'"'})+"\"";
        },sizeof(Ptr),string_id);

        add_function("run_in_new_unit",[this](Context& ctx){
            standard_sub_process(ctx);
            Workshop_Unit* workshop = new Workshop_Unit();
            workshop->uargs << uargs;
            std::string unitcode = ctx.node().getString(0).to_std();
            workshop->start_thread([workshop, unitcode]() mutable {
                workshop->run(workshop->process(unitcode));
            });
        });

        add_function("is_value_ptr",[this](Context& ctx){
            standard_sub_process(ctx);
            bool b = is_ptr_alias(ctx.node().c0().value().type());
            ctx.node().set((void*)&b);
        },1,bool_id);
        add_function("YAPA_level_of_value",[this](Context& ctx){
            standard_sub_process(ctx);
            uint32_t myid = ctx.node().c0().value().type();
            int i = -1;
            for(int YAPA_level=0;YAPA_level<YAPAs.length();YAPA_level++) {
                if(i>0) {break;}
                for(int y=0;y<YAPAs[YAPA_level].length();y++) {
                    if(YAPAs[YAPA_level][y]==myid) {
                        i = YAPA_level; break;
                    }
                }
            }
            ctx.node().set((void*)&i);
        },4,int_id);

        add_function("max",[this](Context& ctx){
            standard_sub_process(ctx);
            if(ctx.node().left().value().type()==float_id) {
                float num = std::max(ctx.node().getFloat(0),ctx.node().getFloat(1));
                ctx.node().value().type(float_id);
                ctx.node().value().set((void*)&num);
            } else {
                int num = std::max(ctx.node().getInt(0),ctx.node().getInt(1));
                ctx.node().value().set((void*)&num);
            }
        },int_id);
        add_function("min",[this](Context& ctx){
            standard_sub_process(ctx);
            if(ctx.node().left().value().type()==float_id) {
                float num = std::min(ctx.node().getFloat(0),ctx.node().getFloat(1));
                ctx.node().value().type(float_id);
                ctx.node().value().set((void*)&num);
            } else {
                int num = std::min(ctx.node().getInt(0),ctx.node().getInt(1));
                ctx.node().value().set((void*)&num);
            }
        },int_id);
        add_function("abs",[this](Context& ctx){
            standard_sub_process(ctx);
            if(ctx.node().left().value().type()==float_id) {
                float num = std::abs(ctx.node().getFloat(0));
                ctx.node().value().type(float_id);
                ctx.node().value().set((void*)&num);
            } else {
                float num = std::abs(ctx.node().getInt(0));
                ctx.node().value().set((void*)&num);
            }
        },int_id);


        x_handlers[make_tokenized_keyword("repeat")] = [this](Context& ctx) {
            standard_sub_process(ctx);
            Node scope = ctx.node().scopes()[0];
            int times = ctx.node().getInt(0);
            for(int i=0;i<times;i++) {
                uint32_t result = standard_travel_pass(scope, ctx.sub());
                if(result > 0) {
                    uint32_t kind = result % 4;
                    if(kind == 2 || kind == 3) {//Break or continue
                        if(result>=4) {
                            result -= 4;//Consume one magnitude
                            ctx.state(result);//And propagate up
                        } 
                        if(kind == 2) {break;} //Otherwise break away
                        continue;
                    } else { //If it's a return, pass it up
                        ctx.state(result);
                        break;
                    }
                }
            }
        };  


        add_function("string_is_alphanum",[this](Context& ctx){
            standard_sub_process(ctx);
            string s = ctx.node().getString(0);
            Col& col = s.col();
            bool b = true;
            for(uint32_t i=0;i<col.length();i++) {
                unsigned char c = *(unsigned char*)col.sget(i);
                if(!((c>='0'&&c<='9') || (c>='A'&&c<='Z') || (c>='a'&&c<='z'))) {
                    b = false;
                    break;
                }
            }
    
            ctx.node().value().set((void*)&b);
        },bool_id);
        add_function("string_is_safe_filename",[this](Context& ctx){
            standard_sub_process(ctx);
            string s = ctx.node().getString(0);
            Col& col = s.col();
            uint32_t len = col.length();
            bool b = (len>0 && len<=32);
            for(uint32_t i=0; b && i<len; i++) {
                unsigned char c = *(unsigned char*)col.sget(i);
                b = (c>='0'&&c<='9') || (c>='A'&&c<='Z') || (c>='a'&&c<='z') || c=='-' || c=='_';
            }
            ctx.node().value().set((void*)&b);
        },bool_id);

        add_function("random",[this](Context& ctx){
            node_col children = ctx.node().children();
            process_node(ctx,children[randi(0,children.length()-1)]);
        });
        add_function("mult_by_factor",[this](Context& ctx){
            standard_sub_process(ctx);
            int a = ctx.node().getInt(0);
            float f = ctx.node().getFloat(1);
            int r = a*f;
            ctx.node().value().set((void*)&r);
        },4,int_id);

        add_function("subunit_info",[this](Context& ctx){
            standard_sub_process(ctx);
            ColColCol& sub = resolve_to_subunit(ctx.node().getPtr(0));
            string output = resolve_string_ticket(ctx.node());
            output = subunit_info(sub);
        },sizeof(Ptr),string_id);

        add_function("compile_and_run",[this](Context& ctx){
            Stage* old_stage = active_stage;
            standard_sub_process(ctx);
            std::string source = ctx.node().getString(0).to_std();
            float old_at_x = at_x; float old_at_y = at_y; float old_at_z = at_z;
            at_x = 0.0f; at_y = 0.0f; last_z++; at_z = last_z;
            Node root = tokenize(source);
            root.z(at_z);
            at_x = old_at_x; at_y = old_at_y; at_z = old_at_z;
            compile(root);
            start_logged_stage(x_handlers);
            standard_travel_pass(root);
            end_logged_stage();

            ColColCol& subunit = resolve_to_subunit(root);
            subunit.gen++;
            subunits.free.push(indexof_subunit(subunit.storage)); //<- Make a proper method later
            nuke_subunit(subunit);
            active_stage = old_stage;
        });
        add_function("compile_and_run_local",[this](Context& ctx){
            Stage* old_stage = active_stage;
            standard_sub_process(ctx);
            std::string source = ctx.node().getString(0).to_std();
            float old_at_x = at_x; float old_at_y = at_y; float old_at_z = at_z;
            at_x = 0.0f; at_y = 0.0f; last_z++; at_z = last_z;
            Node root = tokenize(source,ctx.root());
            root.z(at_z);
            at_x = old_at_x; at_y = old_at_y; at_z = old_at_z;
            compile(root);
            start_logged_stage(x_handlers);
            standard_travel_pass(root);
            end_logged_stage();
            active_stage = old_stage;
        });
        add_function("compile_and_run_in",[this](Context& ctx){
            standard_sub_process(ctx);
            Workshop_Unit* compiler = dynamic_cast<Workshop_Unit*>(retrive_unit(ctx.node().getPtr(1).unit));
            Stage* old_stage = compiler->active_stage;
            std::string source = ctx.node().getString(0).to_std();
            float old_at_x = compiler->at_x; float old_at_y = compiler->at_y; float old_at_z = compiler->at_z;
            compiler->at_x = 0.0f; compiler->at_y = 0.0f; compiler->last_z++; compiler->at_z = compiler->last_z;
            Node root = compiler->process(source);
            root.z(compiler->at_z);
            compiler->at_x = old_at_x; compiler->at_y = old_at_y; compiler->at_z = old_at_z;
            compiler->compile(root);
            compiler->start_logged_stage(x_handlers);
            compiler->standard_travel_pass(root);
            compiler->end_logged_stage();
            compiler->active_stage = old_stage;
        });
        add_function("compile_in",[this](Context& ctx){
            standard_sub_process(ctx);
            Workshop_Unit* compiler = dynamic_cast<Workshop_Unit*>(retrive_unit(ctx.node().getPtr(1).unit));
            Stage* old_stage = compiler->active_stage;
            std::string source = ctx.node().getString(0).to_std();
            float old_at_x = compiler->at_x; float old_at_y = compiler->at_y; float old_at_z = compiler->at_z;
            compiler->at_x = 0.0f; compiler->at_y = 0.0f; compiler->last_z++; compiler->at_z = compiler->last_z;
            Node root = compiler->process(source);
            root.z(compiler->at_z);
            compiler->at_x = old_at_x; compiler->at_y = old_at_y; compiler->at_z = old_at_z;
            compiler->compile(root);
            compiler->active_stage = old_stage;
            ctx.node().value().set(&root);
        },sizeof(Ptr),node_id);
        add_function("acquire_unit",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string label = ctx.node().getString(0).to_std();
            Ptr p = acquire_unit<Workshop_Unit>(label);
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),subunit_id);
        add_function("label_of_type_in",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string fallback = "UNDEFINED";
            resolve_string_ticket(ctx.node()) = retrive_unit(ctx.node().getPtr(1).unit)->labels.getOrDefault(ctx.node().getInt(0),fallback);
        },sizeof(Ptr),string_id);


        x_handlers[in_id] = [this](Context& ctx){
            Node this_node = ctx.node();
            uint32_t target_type = ctx.node().in_scope().owner().sub_type();
            std::string stage_name = ctx.node().children()[0].name().to_std();
            Workshop_Unit* compiler = dynamic_cast<Workshop_Unit*>(retrive_unit(ctx.root().unit));
            if(!compiler->stages.hasKey(stage_name)) {
                print(red("in_id:x_handler unknown stage "+stage_name));
                return;
            }
            g_ptr<Stage> stage = compiler->stages.get(stage_name);
            (*stage)[target_type] = [compiler,this_node](Context& ctx) mutable {
                g_ptr<Stage> old_stage = compiler->active_stage;

                compiler->start_stage(compiler->x_handlers);
                compiler->standard_travel_pass(this_node.scopes()[0],ctx);
                compiler->start_stage(old_stage);
                
            };
            Node target_scope = this_node.scopes()[0];
            compiler->types[handler_type_id][target_type].put(stage_name,(void*)&target_scope);
        };

        add_function("tokenize_and_assemble",[this](Context& ctx){
            Stage* old_stage = active_stage;
            standard_sub_process(ctx);
            std::string source = ctx.node().getString(0).to_std();
            float old_at_x = at_x; float old_at_y = at_y; float old_at_z = at_z;
            at_x = 0.0f; at_y = 0.0f; last_z++; at_z = last_z;
            Node root = process(source);
            root.z(at_z);
            at_x = old_at_x; at_y = old_at_y; at_z = old_at_z;
            start_logged_stage(a_handlers);
            standard_direct_pass(root);
            end_logged_stage();
            ctx.node().value().set((void*)&root);
            active_stage = old_stage;
        },sizeof(Ptr),node_id);

        add_function("inspect_Ptr",[this](Context& ctx){
            standard_sub_process(ctx);
            string output = resolve_string_ticket(ctx.node());
            output.col().clear();
            Ptr ptr = ctx.node().getPtr(0);
            output.push(Ptr_as_string(ptr));
            Col& col = resolve_to_col(ptr);
            if(ptr.gen!=col.gen) {
                output.push(" [STALE:");
                output.push(std::to_string(col.gen-ptr.gen));
                output.push("]");
            }
        },sizeof(Ptr),string_id);

        add_function("ctx_source",[this](Context& ctx){
            if(!is_live(ctx.source())) {
                ctx.source(get_ticket(ctx.source(),1,char_id));
            }
            Ptr ctxsource = ctx.source();
            ctx.node().value().set(&ctxsource);
        },sizeof(Ptr),string_id);

        add_function("children_to_string",[this](Context& ctx){
            resolve_string_ticket(ctx.node()) = children_to_string(ctx.node().getContext(0));
        },sizeof(Ptr),string_id);

        add_function("assert",[this](Context& ctx){
            standard_sub_process(ctx);
            if(!is_val_truthy(ctx.node().c0().value())) {
                if(ctx.node().children().length()>1) {
                    throw_error(ctx.node().getString(1).to_std());
                } else {
                    throw_error("Assert failed");
                }
            }   
        },"void assert(any expression, optional string message)\n    throws an error with the message (or assert failed) if the expression is false.");


     



        // add_function("CHECK_STACK",[this](Context& ctx){
        //     pthread_t self = pthread_self();
        //     void* stack_addr = pthread_get_stackaddr_np(self); // top of stack (highest address)
        //     size_t stack_size = pthread_get_stacksize_np(self); // total size
        
        //     int local_var;
        //     void* current_sp = &local_var;
        
        //     // stack grows down, stack_addr is the high end, so bottom = stack_addr - stack_size
        //     void* stack_bottom = (char*)stack_addr - stack_size;
        //     ptrdiff_t remaining = (char*)current_sp - (char*)stack_bottom;
        
        //     printf("Stack total: %zu bytes (%.2f MB), remaining to bottom: %ld bytes (%.2f MB)\n",
        //            stack_size, stack_size / (1024.0*1024.0),
        //            remaining, remaining / (1024.0*1024.0));
        // });

        add_function("free_subunit",[this](Context& ctx){
            standard_sub_process(ctx);
            Workshop_Unit* unit = dynamic_cast<Workshop_Unit*>(retrive_unit(ctx.node().getPtr(0).unit));
            ColColCol& subunit = resolve_to_subunit(ctx.node().getPtr(0));
            subunit.gen++;
            unit->subunits.free.push(unit->indexof_subunit(subunit.storage)); //<- Make a proper method later
            nuke_subunit(subunit);
        });

        add_function("strip_ansi",[this](Context& ctx){
            standard_sub_process(ctx);
            resolve_string_ticket(ctx.node()) = strip_ansi(ctx.node().getString(0).to_std());
        },sizeof(Ptr),string_id);

        add_function("escape_ats",[this](Context& ctx){
            standard_sub_process(ctx);
            resolve_string_ticket(ctx.node()) = at_escape_string(ctx.node().getString(0).to_std());
        },sizeof(Ptr),string_id);
        add_function("unescape_ats",[this](Context& ctx){
            standard_sub_process(ctx);
            resolve_string_ticket(ctx.node()) = at_unescape_string(ctx.node().getString(0).to_std());
        },sizeof(Ptr),string_id);
    }
}