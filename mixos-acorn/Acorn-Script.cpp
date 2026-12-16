#include "../mixos-acorn/Acorn-Script.hpp"

namespace Acorn {
    bool Acorn_Script::YAPA_sub_process(Context& ctx, uint32_t id) {
        uint32_t old_type = ctx.node().type();
        standard_sub_process(ctx);
        CHECK_ERROR_VAL(true,"Error during YAPA_sub_process some child of ",labels[old_type]," at ",position_of_node(ctx.node()));
        if(ctx.node().type()!=old_type) {standard_process(ctx); return true;}
        if(ctx.node().left().value().type()!=id) {
            if(resolve_overload(ctx.node())) {
                ctx.node().left().resolved(true);
                ctx.node().right().resolved(true);
                standard_process(ctx);
                return true;
            }
        }
        CHECK_ERROR_VAL(true,"Error while finishing the YAPA_sub_process of ",labels[old_type]," at ",position_of_node(ctx.node()));
        return false;
    }


    void Acorn_Script::YAPA_init(Ptr push_to, Node node, bool is_indirect) {
        uint32_t children_count = node.children().length();
        if(children_count==0) {return;}

        resize_col(push_to,children_count);

        // Col& to = resolve_to_col(push_to);
        // if(to.element_size==0) {
        //     throw_error("YAPA:init Unable to initlize into a column with element size of 0");
        //     return;
        // }
        // if(is_ptr_alias(to.tag)) {
        //     while(to.length()>children_count) {
        //         Ptr popped;
        //         to.pop(&popped);
        //         if(is_owning(popped)) {
        //             recycle(popped);
        //         }
        //     }   
        // } else {
        //     to.erase();
        // }
        // to.QCol::push_default((children_count*to.element_size)-to.size);
        for(uint32_t i=0;i<node.children().length();i++) {
            Node prop = node.children()[i];  
            Node c = prop; 
            uint32_t labelsize = 0;
            uint32_t labellookup_type = 0;
            void* labeldata = nullptr;
            uint32_t label_assignto = 0;
            Ptr normalized;
            if(c.type()==init_property_id) {
                labeldata = YAPA_key_data(prop.left(),labelsize,labellookup_type);
                if(is_immutable_ptr_alias(labellookup_type)) {normalized = *(Ptr*)labeldata; normalized.normalize(); labeldata = &normalized;}
                if(labellookup_type==identifier_id) {labellookup_type=string_id;}
                c = prop.right();
            } 
            CHECK_ERROR("Error while initilizing YAPA prop ",node_basic_info_with_children_and_position(prop));
            Ptr dataptr;
            if(is_indirect) {
                if(labeldata) {
                    if(!resolve_to_col(push_to).hasKey(labeldata,labelsize)) {
                        label_assignto = i;
                        dataptr = *(Ptr*)resolve_to_col(push_to).get(i);
                        if(!is_owning(dataptr)) {
                            dataptr = get_ticket(push_to,1,duck_id);
                            resolve_to_col(push_to).set(i,(void*)&dataptr);
                        }
                    } else {
                        Ptr& oldptr = *(Ptr*)resolve_to_col(push_to).get(labeldata,labelsize);
                        if(!is_owning(oldptr)) {
                            dataptr = get_ticket(push_to,1,duck_id);
                            oldptr = dataptr;
                        } else {
                            dataptr = oldptr;
                        }
                        labeldata = nullptr;
                    }
                } else {
                    dataptr = *(Ptr*)resolve_to_col(push_to).get(i);
                    if(!is_owning(dataptr)) {
                        dataptr = get_ticket(push_to,1,duck_id);
                        resolve_to_col(push_to).set(i,(void*)&dataptr);
                    }
                }
            } else {
                dataptr = push_to;
                dataptr.sidx = i;
                if(labeldata) {
                    if(!resolve_to_col(push_to).hasKey(labeldata,labelsize)) {
                        label_assignto = dataptr.sidx;
                    } else {
                        dataptr.sidx = resolve_to_col(push_to).getidx(labeldata,labelsize);
                        labeldata = nullptr;
                    }
                }
            }
            // print("ASSIGNING: ",Ptr_as_string(dataptr));
            // if(is_indirect) {
            //     print_column(resolve_to_col(dataptr));
            // }
            // print_column(resolve_to_col(push_to));
            // print("----");
            assign(dataptr,c.value().data_ptr(),0,c.value().type());
            CHECK_ERROR("Error while assigning inital YAPA prop ",Ptr_as_string(prop),": ",node_basic_info_with_children_and_position(prop));
            if(labeldata) { //Label assignment happens here because resize_col when changing esize in assign erases cells.
                resolve_to_col(push_to).addcell(label_assignto,labeldata,labelsize,labellookup_type);
            }
        }
    };



    void Acorn_Script::YAPA_add(uint32_t YAPA_level, uint32_t id, bool is_indirect, Context& ctx, Ptr ptr, Ptr& p, uint32_t tag, string label, Value typeval) {
        Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
        uint32_t index = 0;

        if(YAPA_level>1) {
            if(col.specialization==Spec::PTR_COL) {
                index = ((PtrColColCol&)col).add_idx();
                Col& new_col = ((PtrColColCol&)col)[index];
                new_col.tag = tag;
            } else {
                index = col.add_idx();
                Col& new_col = *(Col*)col[index];
                new_col.tag = tag;
                if(YAPA_level>2) {
                    new_col.specialization = Spec::COL; new_col.element_size = sizeof(Col);
                } else {
                    if(is_live(typeval)) {
                        new_col.tag = typeval.type();
                        new_col.element_size = typeval.size();
                    }
                }
            }
            p[YAPA_level] = index;
            if(YAPA_level==4) {
                p.cachelevel = 3;
                p.cache = &((PtrColColCol&)col)[index];
            }
        } else {
            index = col.length();
            if(is_indirect) {
                Ptr ticket = get_ticket(ptr,0,duck_id);
                Col& res = resolve_YAPA_ptr(ptr,YAPA_level);
                if(res.element_size!=sizeof(Ptr)) {
                    throw_error("Bad alias, treating ",Ptr_as_string(ptr)," as if it refred to a level 1 indirect YAPA");
                } else {
                    res.push((void*)&ticket);
                }
            } else {
                resolve_YAPA_ptr(ptr,YAPA_level).push_default();
                p = ptr;
            }
            p.sidx = index;
        }
        CHECK_ERROR("Error while adding in "+labels[id]+" add");
        Col& colt = resolve_YAPA_ptr(ptr,YAPA_level);
        if(is_live(label)&&label.length()>0) {
            colt.addcell(index,label.col().storage,label.length(),string_id);
            if(YAPA_level>1) {
                if(colt.specialization==Spec::PTR_COL) {
                    ((PtrColColCol&)colt)[index].label = label.to_std();
                } else {
                    ((ColCol&)colt)[index].label = label.to_std();
                }
            }
        }
    };

    void Acorn_Script::YAPA_get(uint32_t YAPA_level, uint32_t id, bool is_indirect, Context& ctx, bool key_on_right, bool error_on_key_not_found, bool use_indexes) {
        if(YAPA_sub_process(ctx,id)) {return;}

        // if(fire_watchers(ctx,ctx.node().left())) {return;} //<- a little experiment, expand on this later maybe.

        Ptr ptr = ctx.node().getPtr(0);
        CHECK_ERROR("Invalid Ptr for "+labels[id]+" get");
        Col& col = resolve_YAPA_ptr(ptr,YAPA_level);

        Node key = key_on_right?ctx.node().right():ctx.node().right().c0();

        uint32_t size = 0;
        uint32_t lookup_type = 0;
        void* data = YAPA_key_data(key,size,lookup_type);
        Ptr normalized;
        if(is_immutable_ptr_alias(lookup_type)) {normalized = *(Ptr*)data; normalized.normalize(); data = &normalized;}
        if(use_indexes&&lookup_type==int_id) {
            if(!is_live(key.value())) {throw_error(labels[id]+" get, key has a dead value",Ptr_as_string(ptr)); ptr.specialization = _DEADSPEC; return;}
            int index = key.getInt();
            if(index<col.length()) {
                ptr[YAPA_level] = index;
            } else {
                throw_error(labels[id]+" get, index ",index,+" out of bounds on ",Ptr_as_string(ptr));
                ptr.specialization = _DEADSPEC;
                return;
            }
        } else {
            if(col.hasKey(data,size)) {
                ptr[YAPA_level] = col.getidx(data,size);
            } else {
                if(error_on_key_not_found) {
                    throw_error(labels[id]+" get, Key not found");
                    ptr.specialization = _DEADSPEC;
                    return; 
                } else {
                    if(!is_live(key.value())) {throw_error(labels[id]+" get, key has a dead value",Ptr_as_string(ptr)); ptr.specialization = _DEADSPEC; return;}
                    YAPA_add(YAPA_level,id,is_indirect,ctx,ptr,ptr,YAPA_level>1?0:duck_id,key.value().type()==string_id?key.getString():key.name(),deadptr);
                }
            }
        }

        if(YAPA_level>1) {
            ctx.node().value().set((void*)&ptr);
        } else if(is_indirect) {
            void* ptrdata = resolve_ptr(ptr);
            CHECK_ERROR("Bad data at Ptr: ",Ptr_to_string(ptr,ptr.cachelevel));
            DEBUG_ONLY(
                if(resolve_to_col(ptr).element_size!=sizeof(Ptr)) {
                    throw_error("Wrongly tagged indirect Ptr: ",Ptr_to_string(ptr,ptr.cachelevel));
                    return;
                }
            );
            Ptr inner = *(Ptr*)ptrdata;
            Col& innercol = resolve_to_col(inner);
            if(innercol.tag==function_id&&key.has_qual(lparen_id)) {
                key.type(lambda_call_id);
                key.value().data_ptr(inner);
                key.value().type(innercol.tag); key.value().size(innercol.element_size);
                if(resolve_overload(ctx.node())) {
                    standard_process(ctx);
                }
            } else {
                ctx.node().value().data_ptr(inner);
                sync_value(ctx);
                //Temporary measure as of 0.7.6 until it can be decided wether assign should retype values or if it should always leave it to sync_value to fire
                //The reason for this is sync_value won't resolve overloads unless the datacol and value type don't match, and assign (from equals) makes them match.
                // if(ctx.root().type()==equals_id||ctx.root().sub_type()==equals_id) {
                //     if(ctx.node().value().type()==string_id&&ctx.node().value().data_col().tag==duck_id) { //<- very much a quick kludge, remove this as soon as possible. The issue causing this is quite niche, it is when a ndoe that previously resolved it's dynamic field is called with an object that hasn't and fails to initlize because of how fucked assingment is right now.  
                //         Ptr newticket = get_ticket(ctx.node().value().data_ptr(),1,char_id);
                //         ctx.node().value().retype(string_id,sizeof(Ptr));
                //         ctx.node().value().data_col().set(0,(void*)&newticket);
                //     }
                //     if(resolve_overload(ctx.root())) {
                //         mark_and_skip(ctx);
                //     }
                // } else {
                //     sync_value(ctx);
                // }
            }
        } else {
            ctx.node().value().data_ptr(ptr);
            sync_value(ctx);
            //Temporary measure as of 0.7.6 until it can be decided wether assign should retype values or if it should always leave it to sync_value to fire
            //The reason for this is sync_value won't resolve overloads unless the datacol and value type don't match, and assign (from equals) makes them match.
            // if(ctx.root().type()==equals_id||ctx.root().sub_type()==equals_id) {
            //     if(resolve_overload(ctx.root())) {
            //         mark_and_skip(ctx);
            //     }
            // } else {
            //     sync_value(ctx);
            // }
        }
        CHECK_ERROR("Error during "+labels[id]+" get");

    };


    uint32_t Acorn_Script::register_YAPA_type(const std::string& label, uint32_t YAPA_level, uint32_t id, bool is_indirect) {
        Value get_value = deadptr;
        YAPAs[YAPA_level].push(id);
        is_YAPA_indirect.put(id,is_indirect);
        setup_typedata_for(id,sizeof(Ptr));

        if(YAPA_level==1) get_value = make_global_value();
        else if(YAPA_level==2) get_value = make_global_value(ptr_id,sizeof(Ptr));
        else if(YAPA_level==3) get_value = make_global_value(colcol_id,sizeof(Ptr));     
        else if(YAPA_level==4) get_value = make_global_value(colcolcol_id,sizeof(Ptr));  
        else if(YAPA_level==5) get_value = make_global_value(subunit_id,sizeof(Ptr));  

       

        overload_type(id,".'as'(any)",label+"_AS",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" as");
            Node right = ctx.node().right();
            Node arg = right.c0();
            if(arg.type()==arg.value().type()) { 
                ctx.node().value().type(arg.value().type());
            } else {
                if(arg.value().type()==int_id) {
                    ctx.node().value().type(arg.getInt());
                }
            }
            ctx.node().value().set((void*)&ptr);
            if(right.sub_type()!=0&&ctx.node().value().type()==right.sub_type()) {return;}
            right.sub_type(ctx.node().value().type());
            if(resolve_overload(ctx.root())) {
                mark_and_skip(ctx);
            }
        });

        overload_type(id,".'length'",label+"_LENGTH",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            uint32_t old_type = ctx.node().type();
            standard_sub_process(ctx);
            if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" length");
            int len = resolve_YAPA_ptr(ptr,YAPA_level).length();
            ctx.node().value().set((void*)&len);
        });


        
      
        overload_type(id,list<std::string>{".UNDEFINED",".UNDEFINED(...)"},label+"_DUCK_GET",get_value,[this,YAPA_level,id,is_indirect](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,true,false);
        });
        uint32_t idxget_id = overload_type(id,"[any]",label+"_IDXGET",get_value,[this,YAPA_level,id,is_indirect](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,true,false);
        });
        // r_handlers[idxget_id] = [this](Context& ctx){
        //     fire_quals(ctx,ctx.node().right().value());
        // };
        overload_type(id,".'get'(any)",label+"_GET",get_value,[this,is_indirect,id,YAPA_level](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,false,true);
        });
        overload_type(id,".'lookup'(any)",label+"_LOOKUP",get_value,[this,is_indirect,id,YAPA_level](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,false,true,false);
        });
        overload_type(id,".'getOrPut'(any)",label+"_GETORPUT",get_value,[this,YAPA_level,id,is_indirect](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,false,false);
        });

        overload_type(id,list<std::string>{".LAMBDA_CALL",".LAMBDA_CALL(...)"},label+"_DOT_CALL",get_value,[this,YAPA_level,id,is_indirect](Context& ctx){
            process_node(ctx,ctx.node().right());
        });
        
        overload_type(id,".'init'(...)",label+"_INIT",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level,is_indirect](Context& ctx){
            for(int i=0;i<ctx.node().right().children().length();i++) {
                if(ctx.node().right().children()[i].type()==property_id) {ctx.node().right().children()[i].type(init_property_id);}
            }
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            YAPA_init(ptr,ctx.node().right(),is_indirect);
            ctx.node().value().set((void*)&ptr);

            fire_quals(ctx,ctx.node().left().value());
        });

        x_handlers[to_prefix_id(id)] = [this,id,YAPA_level,is_indirect](Context& ctx){
            if(is_first_type_qual(ctx)&&ctx.node().type()==var_decl_id||ctx.node().type()==to_decl_id(amp_id)) {
                if(!ctx.node().children().empty()&&is_live(ctx.node().value().data_ptr())) {
                    ctx.node().value().data_col().set(0,&deadptr);
                }
                Ptr push_to = deadptr;
                if(is_indirect) {
                    push_to = resolve_ticket(ctx.node(),sizeof(Ptr),id);
                } else {
                    if(ctx.node().value().sub_type()!=0) {
                        push_to = resolve_ticket(ctx.node(),ctx.node().value().sub_size(),ctx.node().value().sub_type());
                    } else if(ctx.node().value().type()==string_id) {
                        push_to = resolve_ticket(ctx.node(),1,char_id);
                    } 
                    
                    // else {
                    //     push_to = resolve_ticket(ctx.node(),0,duck_id);
                    // }
                }
                if(!ctx.node().children().empty()) {
                    standard_sub_process(ctx);
                    YAPA_init(push_to,ctx.node(),is_indirect);
                }
            }
        };

        x_handlers[id] = [this,id,YAPA_level,is_indirect](Context& ctx){
            if(!ctx.node().children().empty()) {
                for(uint32_t i=0;i<ctx.node().children().length();i++) {
                    if(ctx.node().children()[i].type()==property_id) {ctx.node().children()[i].type(init_property_id);}
                }
                if(YAPA_sub_process(ctx,id)) return;
                Ptr push_to = deadptr;
                if(is_indirect) {
                    push_to = resolve_ticket(ctx.node(),sizeof(Ptr),id);
                } else {
                    if(ctx.node().value().sub_type()!=0) {
                        push_to = resolve_ticket(ctx.node(),ctx.node().value().sub_size(),ctx.node().value().sub_type());
                    } else if(ctx.node().value().type()==string_id) {
                        push_to = resolve_ticket(ctx.node(),1,char_id);
                    } else {
                        push_to = resolve_ticket(ctx.node(),0,duck_id);
                    }
                }
                YAPA_init(push_to,ctx.node(),is_indirect);
            }
        };

        overload_type(id,".'register'(string)",label+"_REGISTER",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level,is_indirect](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            std::string label = ctx.node().right().getString(0).to_std();
            switch(YAPA_level) {
                case 3:
                    subunits.addcell(ptr.pool,label.data(),label.length(),string_id);
                    resolve_to_subunit(ptr).label = label;
                break;
                case 2:
                    resolve_to_subunit(ptr).addcell(ptr.pool,label.data(),label.length(),string_id);
                    resolve_to_pool(ptr).label = label;
                break;
                case 1:
                    resolve_to_pool(ptr).addcell(ptr.idx,label.data(),label.length(),string_id);
                    resolve_to_col(ptr).label = label;
                break;
                default: break;
            }
            ctx.node().value().set((void*)&ptr);
        });

        overload_type(id,".'take'(any)",label+"_TAKE",get_value,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" take");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            Value arg = ctx.node().right().c0().value();
            if(arg.type()==int_id) {
                int index = *(int*)arg.get();
                sync_value(ctx,&col);
                ctx.node().value().set(col.get((uint32_t)index));
                col.removeAt(index);
            }
        });
        overload_type(id,".'pop'",label+"_POP",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" pop");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            col.removeAt(col.length()-1);
            // if(YAPA_level==1&&ctx.node().value().type()==0) {
            //     ctx.node().value().type(col.tag);
            //     ctx.node().value().size(col.element_size);
            //     resolve_overload(ctx,false);
            // }
            // void* data = malloc(col.element_size);
            // col.pop(data);
            //ctx.node().value().set(data);
        });



        auto YAPA_has = [this,YAPA_level,id,is_indirect](Context& ctx, bool key_on_right) {
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" has");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);

            Node key = key_on_right?ctx.node().right():ctx.node().right().c0();
            uint32_t size = 0;
            uint32_t lookup_type = 0;
            void* data = YAPA_key_data(key,size,lookup_type);
            Ptr normalized;
            if(is_immutable_ptr_alias(lookup_type)) {normalized = *(Ptr*)data; normalized.normalize(); data = &normalized;}
            bool has_thing = col.hasKey(data,size);
            ctx.node().value().set((void*)&has_thing);
        };
        overload_type(id,".'has'(any)",label+"_HAS",make_global_value(bool_id),[this,YAPA_has](Context& ctx){
            YAPA_has(ctx,false);
        });
        overload_type(id,".?any",label+"_DOT_HAS",make_global_value(bool_id),[this,YAPA_has](Context& ctx){
            YAPA_has(ctx,true);
        });
        overload_type(id,".'indexof'(any)",label+"_INDEXOF",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" length");
            Col& owner = resolve_YAPA_ptr(ptr,YAPA_level);
            Value key = ctx.node().right().c0().value();
            int index = 0;
            if(key.type()==string_id) {
                std::string label = ctx.node().right().getString(0).to_std();
                for(int i=0;i<owner.length();i++) {
                    if(((ColCol&)owner).get(i).label==label) {
                        index = i; break;
                    }
                }
            } else if(is_ptr_alias(key.type())) {
                Col& col = resolve_YAPA_ptr(ctx.node().right().getPtr(0),YAPA_level-1);
                index = owner.indexof(&col);
            }
            ctx.node().value().set((void*)&index);
        });

        overload_type(id,list<std::string>{".'put'(any,any)"},label+"_PUT",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" put");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);

            Node key = ctx.node().right().c0();
            uint32_t size = 0;
            uint32_t lookup_type = 0;
            void* data = YAPA_key_data(key,size,lookup_type);
            if(lookup_type==identifier_id) {lookup_type=string_id;}

            Value rv = ctx.node().right().c1().value();
            if(col.tag!=rv.type()&&!(col.empty()||col.tag==duck_id||col.tag==0||(is_mutable_ptr_alias(id)&&is_mutable_ptr_alias(rv.type())))) {
                throw_error("Can not put a ",labels[rv.type()]," into a col storing ",labels[col.tag],"s");
                ctx.node().value().set((void*)&ptr);
                return;
            } else {
                ptr.sidx = col.length();
                col.push_default();
                Ptr normalized;
                if(is_immutable_ptr_alias(lookup_type)) {normalized = *(Ptr*)data; normalized.normalize(); data = &normalized;}
                col.addcell(ptr.sidx,data,size,lookup_type);
                assign(ptr,rv.data_ptr(),0,rv.type());
            }
            ctx.node().value().set((void*)&ptr);
        });

        if(YAPA_level==1) {
            overload_type(id,".'push'(any)",label+"_PUSH",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
                if(YAPA_sub_process(ctx,id)) return;
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" push");
                Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
                Value rv = ctx.node().right().c0().value();
                if(col.tag!=rv.type()&&!(col.empty()||col.tag==duck_id||col.tag==0||(is_mutable_ptr_alias(id)&&is_mutable_ptr_alias(rv.type())))) {
                    throw_error("Can not push a ",labels[rv.type()]," to a col storing ",labels[col.tag],"s");
                    ctx.node().value().set((void*)&ptr);
                    return;
                } else {
                    ptr.sidx = col.length();
                    col.push_default();
                    assign(ptr,rv.data_ptr(),0,rv.type());
                }
                ctx.node().value().set((void*)&ptr);
            });
            overload_type(id,"<<any",label+"_PUSH_OP",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
                if(YAPA_sub_process(ctx,id)) return;
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" push");
                Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
                Value rv = ctx.node().right().value();
                if(col.tag!=rv.type()&&!(col.empty()||col.tag==duck_id||col.tag==0||(is_mutable_ptr_alias(id)&&is_mutable_ptr_alias(rv.type())))) {
                    throw_error("Can not push a ",labels[rv.type()]," to a col storing ",labels[col.tag],"s");
                    ctx.node().value().set((void*)&ptr);
                    return;
                } else {
                    ptr.sidx = col.length();
                    col.push_default();
                    assign(ptr,rv.data_ptr(),0,rv.type());
                }
                ctx.node().value().set((void*)&ptr);
            });
            overload_type(id,".'push_default'",label+"_PUSH_DEFAULT",deadptr,[this,id,YAPA_level](Context& ctx){
                if(YAPA_sub_process(ctx,id)) return;
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" push_default");
                Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
                col.push_default();
            });
        }


        overload_type(id,".'insert'(any)",label+"_INSERT",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" insert");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            Value rv = ctx.node().right().c0().value();
            if(col.tag!=rv.type()&&!(col.empty()||col.tag==duck_id||col.tag==0||(is_mutable_ptr_alias(id)&&is_mutable_ptr_alias(rv.type())))) {
                throw_error("Can not insert a ",labels[rv.type()]," into to a col storing ",labels[col.tag],"s");
                ctx.node().value().set((void*)&ptr);
                return;
            } else {
                uint32_t index = ctx.node().right().getInt(0);
                ptr.sidx = index;
                col.insert_default(index);
                assign(ptr,rv.data_ptr(),0,rv.type());
            }
            ctx.node().value().set((void*)&ptr);
        });

        overload_type(id,".'qset'(any,any)",label+"_QSET",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" qset");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            void* data = ctx.node().right().get(0);
            int width = ctx.node().right().getInt(1);
            CHECK_ERROR("Invalid arguments for "+labels[id]+" qset");
            col.qset(ptr.sidx,data,width);
        });
        overload_type(id,".'set'(any,any)",label+"_SET",get_value,[this,id,YAPA_level,is_indirect](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,false,true);
            CHECK_ERROR("Failure during get for "+labels[id]+" set");
            assign(ctx.node().value(),ctx.node().right().c1().value());
        });
        overload_type(id,".'direct_set'(any,any)",label+"_DIRECT_SET",get_value,[this,id,YAPA_level,is_indirect](Context& ctx){
            YAPA_get(YAPA_level,id,is_indirect,ctx,false,true);
            CHECK_ERROR("Failure during get for "+labels[id]+" direct set");
            ctx.node().value().data_col().set(ctx.node().value().data_ptr().sidx,ctx.node().right().get(1));
        });

        overload_type(id,".'label'",label+"_LABEL",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" label");
            string output = resolve_string_ticket(ctx.node());
            output = resolve_YAPA_ptr(p,YAPA_level).label.to_std();
        });
        overload_type(id,".'label'(string)",label+"_LABEL_SET",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" label set");
            string label = ctx.node().right().getString(0);
            resolve_YAPA_ptr(p,YAPA_level).label = label.to_std();
        });
        overload_type(id,".'tag'",label+"_TAG",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" tag");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t tag = col.tag;
            ctx.node().value().set((void*)&tag);
        });
        overload_type(id,".'tag'(int)",label+"_TAG_SET",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" tag set");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t tag = ctx.node().right().getInt(0);
            col.tag = tag;
        });
        overload_type(id,".'element_size'",label+"_ELEMENT_SIZE",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" element_size");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t element_size = col.element_size;
            ctx.node().value().set((void*)&element_size);
        });
        overload_type(id,".'element_size'(int)",label+"_ELEMENT_SIZE_SET",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" element_size set");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t element_size = ctx.node().right().getInt(0);
            col.element_size = element_size;
        });

        overload_type(id,".'index'",label+"_INDEX",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" index");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t index = col.index;
            ctx.node().value().set((void*)&index);
        });
        overload_type(id,".'index'(int)",label+"_INDEX_SET",make_global_value(int_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" index set");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t index = ctx.node().right().getInt(0);
            col.index = index;
        });

        overload_type(id,".'celllabel'",label+"_CELLLABEL",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            CHECK_ERROR("Left arg of cellabel is invalid");
            string output = resolve_string_ticket(ctx.node());
            Col& cellcol = resolve_YAPA_ptr(p,YAPA_level);
            CCol* cell = cellcol.cells.find_cell(p.sidx);
            if(cell) {
                output = ((QString&)*cell).to_std();
            } else {
                output = "";
            }
        });
        overload_type(id,".'celllabel'(any)",label+"_CELLLABEL_SET",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            CHECK_ERROR("Left arg of cellabel is invalid");
            string label = ctx.node().right().getString(0);
            Col& cellcol = resolve_YAPA_ptr(p,YAPA_level);
            CHECK_ERROR("Unable to resolve some elmenets of celllabel, label pooltag or cellcol");
            
            CCol* cellptr = cellcol.cells.find_cell(p.sidx);
            if(cellptr) {
                uint32_t pos = cellcol.cells.find_cell_idx(p.sidx);
                cellcol.cells.removeAt(pos);
            }
            cellcol.addcell(p.sidx,label.col().storage,label.length(),string_id);
            ctx.node().value().set((void*)&p);
        });


        overload_type(id,".'cellkey'",label+"_CELLKEY",make_global_value(duck_id,0),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            Col& cellcol = resolve_YAPA_ptr(p,YAPA_level);
            CCol* cell = cellcol.cells.find_cell(p[YAPA_level]);
            if(cell) {
                if(cell->tag==0) {
                    throw_error("Unable to get ",labels[id]," cellkey because cell has no tag");
                    return;
                } else {
                    Col& dcol = ctx.node().value().data_col();
                    if(dcol.tag!=cell->tag) {
                        uint32_t esize = size_of(cell->tag);
                        CHECK_ERROR("No size found for tag in ",labels[id]," cellkey");
                        sync_col(ctx.node().value().data_ptr(),cell->tag,esize);
                        
                        if(cell->tag==string_id) {
                            resolve_string_ticket(ctx.node());
                        } else if(is_mutable_ptr_alias(cell->tag)) { 
                            //Unsuppourted for now, because we wouldn't know what the retrived subtype is
                            //For instance the tag might be collection but collection of what?
                            //resolve_ticket(ctx.node(),???,???);
                        }
                    }
                    if(is_mutable_ptr_alias(cell->tag)) {
                        resize_col(ctx.node().getPtr(),cell->size); //<- would normally divide by an esize but since this is only valid for strings this works
                        resolve_to_col(ctx.node().getPtr()).qset(0,cell->storage,cell->size);
                    } else {
                        ctx.node().value().set(cell->storage);
                    }
                }
            } else {
                resize_col(ctx.node().value().data_ptr(),0);
                ctx.node().value().type(duck_id); ctx.node().value().size(0);
            }
            sync_value(ctx);
        });
        overload_type(id,".'cellkey'(any)",label+"_CELLKEY_SET",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            Col& cellcol = resolve_YAPA_ptr(p,YAPA_level);
            CCol* cell = cellcol.cells.find_cell(p[YAPA_level]);

            Node key = ctx.node().right().c0();
            uint32_t size = 0;
            uint32_t lookup_type = 0;
            void* data = YAPA_key_data(key,size,lookup_type);
            Ptr normalized;
            if(is_immutable_ptr_alias(lookup_type)) {normalized = *(Ptr*)data; normalized.normalize(); data = &normalized;}
            if(cell) {
                uint32_t pos = cellcol.cells.find_cell_idx(p[YAPA_level]);
                cellcol.cells.removeAt(pos);
            }
            cellcol.addcell(p[YAPA_level],data,size,lookup_type);
            ctx.node().value().set((void*)&p);
        });

        overload_type(id,".'key'",label+"_KEY",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            string output = resolve_string_ticket(ctx.node());
            Col& cellcol = resolve_YAPA_ptr(p,YAPA_level+1);
            CCol* cell = cellcol.cells.find_cell(p[YAPA_level+1]);
            if(cell) {
                output = ((QString&)*cell).to_std();
            } else {
                output = "";
            }
        });

        overload_type(id,".'remove'",label+"_REMOVE",deadptr,[this,id,YAPA_level,is_indirect](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            CHECK_ERROR("Left arg of remove is invalid");
            Col& col = resolve_YAPA_ptr(p,YAPA_level);
            if(is_indirect||is_ptr_alias(resolve_to_col(p).tag)) {
                Ptr tpr = *(Ptr*)resolve_ptr(p);
                if(is_owning(tpr)) {
                    recycle(tpr);
                }
            }
            col.removeAt(p.sidx);
        });
        overload_type(id,".'remove'(int)",label+"_REMOVE_IDX",deadptr,[this,id,YAPA_level,is_indirect](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            CHECK_ERROR("Left arg of remove is invalid");
            p.sidx = ctx.node().right().getInt(0);
            Col& col = resolve_YAPA_ptr(p,YAPA_level);
            if(is_indirect||is_ptr_alias(resolve_to_col(p).tag)) {
                Ptr tpr = *(Ptr*)resolve_ptr(p);
                if(is_owning(tpr)) {
                    recycle(tpr);
                }
            }
            col.removeAt(p.sidx);
        });

        
        auto do_iter = [this,YAPA_level,is_indirect](Context& ctx, Ptr& ptr, Node body, Node element, Node index, bool backwards = false, std::function<bool()> behaviour = nullptr) {
            Col& col = resolve_YAPA_ptr(ptr, YAPA_level);
            uint32_t len = col.length();
            if(backwards&&len==0) {return;}
                        
            uint32_t i = 0;
            uint32_t* i_ptr = &i;
            if(is_live(index)) {
                if(index.value().type()==duck_id) {
                    index.value().retype(int_id,size_of(int_id));
                    index.value().set((void*)&i);
                }
                i_ptr = (uint32_t*)index.value().get();
                *i_ptr = 0;
            }
            if(backwards) {
                *i_ptr = len-1;
            }
            while((backwards||*i_ptr < len)&&(!backwards||*i_ptr>=0)) {
                ptr[YAPA_level] = *i_ptr;
                if(is_live(element)) {
                    switch(YAPA_level) {
                        case 4: {
                            if(element.value().type()==duck_id) {
                                element.value().retype(colcolcol_id,sizeof(Ptr));
                            }
                            element.value().set((void*)&ptr);
                        } break;
                        case 3: {
                            if(element.value().type()==duck_id) {
                                element.value().retype(colcol_id,sizeof(Ptr));
                            }
                            element.value().set((void*)&ptr);
                        } break;
                        case 2: {
                            if(element.value().type()==duck_id) {
                                element.value().retype(ptr_id,sizeof(Ptr));
                            }
                            element.value().set((void*)&ptr);
                        } break;
                        case 1: {
                            if(is_indirect) {
                                element.value().data_ptr(*(Ptr*)resolve_ptr(ptr));
                            } else {
                                element.value().data_ptr(ptr);
                            }
                            element.value().type(element.value().data_col().tag);
                            element.value().size(element.value().data_col().element_size);
                        } break;
                        default: break;
                    }
                }
                uint32_t result = standard_travel_pass(body, ctx.sub());
                if(result > 0) {
                    uint32_t kind = result % 4;
                    if(kind == 2 || kind == 3) {//Break or continue
                        if(result>=4) {
                            result -= 4;//Consume one magnitude
                            ctx.state(result);//And propagate up
                        } 
                        if(kind == 2) {break;} //Otherwise break away
                        if(backwards) {
                            if(*i_ptr==0) break;
                            (*i_ptr)--;
                        } else {
                            (*i_ptr)++;
                        }
                        continue;
                    } else { //If it's a return, pass it up
                        ctx.state(result);
                        break;
                    }
                }
                if(behaviour) {
                    if(!behaviour()) {break;}
                }
                if(backwards) {
                    if(*i_ptr==0) break;
                    (*i_ptr)--;
                } else {
                    (*i_ptr)++;
                }
            }
        };
        overload_type(id,list<std::string>{".'iter'([](any))",".'iter'(function)"}, label+"_ITER", make_global_value(id,sizeof(Ptr)), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" iter");
            do_iter(ctx,ptr,ctx.node().right().getNode(0).scope(),ctx.node().right().getNode(0).children().last().c0(),deadptr);
            ctx.node().value().set((void*)&ptr);
        });
        overload_type(id,list<std::string>{".'iter'([](any,any))",".'iter'(function)"}, label+"_ITER_IDX", make_global_value(id,sizeof(Ptr)), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" iter idx");
            do_iter(ctx,ptr,ctx.node().right().getNode(0).scope(),ctx.node().right().getNode(0).children().last().c0(),ctx.node().right().getNode(0).children().last().c1());
            ctx.node().value().set((void*)&ptr);
        });

        overload_type(id,list<std::string>{".'iter'(=>)",".'do'(=>)",".'forEach'(=>)",".'values'(=>)"}, label+"_ITER_EXPR", make_global_value(id,sizeof(Ptr)), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" iter expr");
            Node arg = ctx.node().right().c0().left();
            do_iter(ctx,ptr,ctx.node().right().c0().scope(),arg.c0(),(arg.children().length()>1?arg.c1():deadptr));
            ctx.node().value().set((void*)&ptr);
        });

        overload_type(id,list<std::string>{".'every'(=>)"}, label+"_EVERY", make_global_value(bool_id), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" every");
            Node arg = ctx.node().right().c0().left();
            Node body = ctx.node().right().c0().scope();
            bool b = true;
            do_iter(ctx,ptr,body,arg.c0(),(arg.children().length()>1?arg.c1():deadptr),false,[&](){
                if((!is_live(body.owner().value())||!is_live(body.owner().value().data_ptr()))&&body.children().length()==1) {
                    body.owner().value(body.children()[0].value());
                }
                if(!body.owner().getBool()) {
                    b = false;
                    return false;
                }
                return true;
            });
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,list<std::string>{".'some'(=>)"}, label+"_SOME", make_global_value(bool_id), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" some");
            Node arg = ctx.node().right().c0().left();
            Node body = ctx.node().right().c0().scope();
            bool b = false;
            do_iter(ctx,ptr,body,arg.c0(),(arg.children().length()>1?arg.c1():deadptr),false,[&](){
                if((!is_live(body.owner().value())||!is_live(body.owner().value().data_ptr()))&&body.children().length()==1) {
                    body.owner().value(body.children()[0].value());
                }
                if(body.owner().getBool()) {
                    b = true;
                    return false;
                }
                return true;
            });
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,list<std::string>{".'none'(=>)"}, label+"_NONE", make_global_value(bool_id), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" none");
            Node arg = ctx.node().right().c0().left();
            Node body = ctx.node().right().c0().scope();
            bool b = true;
            do_iter(ctx,ptr,body,arg.c0(),(arg.children().length()>1?arg.c1():deadptr),false,[&](){
                if((!is_live(body.owner().value())||!is_live(body.owner().value().data_ptr()))&&body.children().length()==1) {
                    body.owner().value(body.children()[0].value());
                }
                if(body.owner().getBool()) {
                    b = false;
                    return false;
                }
                return true;
            });
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,list<std::string>{".'find'(=>)"}, label+"_FIND", get_value, [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" find");
            Node arg = ctx.node().right().c0().left();
            Node body = ctx.node().right().c0().scope();
            bool b = true;
            do_iter(ctx,ptr,body,arg.c0(),(arg.children().length()>1?arg.c1():deadptr),false,[&](){
                if((!is_live(body.owner().value())||!is_live(body.owner().value().data_ptr()))&&body.children().length()==1) {
                    body.owner().value(body.children()[0].value());
                }
                if(body.owner().getBool()) {
                    ctx.node().value(arg.c0().value());
                    return false;
                }
                return true;
            });
        });

        overload_type(id,".'swap'(int,int)",label+"_SWAP",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr p = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(p,YAPA_level);
            uint32_t from = ctx.node().right().getInt(0);
            uint32_t to = ctx.node().right().getInt(1);
            
            if(from == to) return;

            CCol* fromcell = col.cells.find_cell(from);
            CCol* tocell = col.cells.find_cell(to);
            if(tocell) {tocell->index=from;}
            if(fromcell) {fromcell->index=to;}

            auto* a = static_cast<std::byte*>(col.sget(from));
            auto* b = static_cast<std::byte*>(col.sget(to));
    
            std::swap_ranges(a, a + col.element_size, b);
        });
        overload_type(id,list<std::string>{".'rand'"}, label+"_RAND", get_value, [this,id,YAPA_level,is_indirect](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            uint32_t len = resolve_YAPA_ptr(ptr,YAPA_level).length();
            if(len==0) {return;}
            ptr[YAPA_level] = randi(0,len-1);
            if(YAPA_level>1) {
                ctx.node().value().set((void*)&ptr);
            } else if(is_indirect) {
                void* ptrdata = resolve_ptr(ptr);
                CHECK_ERROR("Bad data at Ptr: ",Ptr_to_string(ptr,ptr.cachelevel));
                Ptr inner = *(Ptr*)ptrdata;
                Col& innercol = resolve_to_col(inner);
                Node key = ctx.node().right();
                if(innercol.tag==function_id&&key.has_qual(lparen_id)) {
                    key.type(lambda_call_id);
                    key.value().data_ptr(inner);
                    key.value().type(innercol.tag); key.value().size(innercol.element_size);
                    if(resolve_overload(ctx.node())) {
                        standard_process(ctx);
                    }
                } else {
                    ctx.node().value().data_ptr(inner);
                    sync_value(ctx);
                }
            } else {
                ctx.node().value().data_ptr(ptr);
                sync_value(ctx);
            }
        });
        overload_type(id,list<std::string>{".'iter_rev'(=>)",".'do_back'(=>)"}, label+"_ITER_EXPR_REV", make_global_value(id,sizeof(Ptr)), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" iter expr reverse");
            Node arg = ctx.node().right().c0().left();
            do_iter(ctx,ptr,ctx.node().right().c0().scope(),arg.c0(),(arg.children().length()>1?arg.c1():deadptr),true);
            ctx.node().value().set((void*)&ptr);
        });

        overload_type(id,list<std::string>{".'starts'(any)"}, label+"_STARTS", make_global_value(bool_id), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            Value comp = ctx.node().right().c0().value();
            bool b = false;
            if(is_live(comp.data_ptr())) {
                Col& mydata = resolve_YAPA_ptr(ptr,YAPA_level);
                if(is_ptr_alias(comp.type())) {
                    Col& data = resolve_to_col(*(Ptr*)comp.get());
                    if(data.tag==mydata.tag&&mydata.size>=data.size) {
                        b = (memcmp(data.storage,mydata.storage,data.size)==0);
                    }
                } else {
                    Col& data = comp.data_col();
                    if(mydata.tag==comp.type()) {
                        b = (memcmp(data.storage,mydata.storage,mydata.element_size)==0);
                    }
                }
            }
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,list<std::string>{".'ends'(any)"}, label+"_ENDS", make_global_value(bool_id), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            Value comp = ctx.node().right().c0().value();
            bool b = false;
            if(is_live(comp.data_ptr())) {
                Col& mydata = resolve_YAPA_ptr(ptr,YAPA_level);
                if(is_ptr_alias(comp.type())) {
                    Col& data = resolve_to_col(*(Ptr*)comp.get());
                    if(data.tag==mydata.tag&&mydata.size>=data.size) {
                        uint32_t offset = mydata.size-data.size;
                        b = (memcmp(data.storage,mydata.storage+offset,data.size)==0);
                    }
                } else {
                    if(mydata.tag==comp.type()) {
                        Col& data = comp.data_col();
                        uint32_t offset = mydata.size-data.size;
                        b = (memcmp(data.storage,mydata.storage+offset,mydata.element_size)==0);
                    }
                }
            }
            ctx.node().value().set((void*)&b);
        });

        //Needs a lot more extra handeling, this is just a stub for now.
        overload_type(id,list<std::string>{".'erase_if'(=>)"}, label+"_ERASE_IF", make_global_value(id,sizeof(Ptr)), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" erase_if");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            Node arg = ctx.node().right().c0().left();
            Node body = ctx.node().right().c0().scope();
            bool b = true;
            do_iter(ctx,ptr,body,arg.c0(),(arg.children().length()>1?arg.c1():deadptr),true,[&](){
                if((!is_live(body.owner().value())||!is_live(body.owner().value().data_ptr()))&&body.children().length()==1) {
                    body.owner().value(body.children()[0].value());
                }
                if(body.owner().getBool()) {
                    col.removeAt(arg.c0().value().data_ptr().sidx);
                }
                return true;
            });
            ctx.node().value().set((void*)&ptr);
        });
        overload_type(id,list<std::string>{".'filter'(=>)"}, label+"_FILTER", make_global_value(id,sizeof(Ptr)), [this,do_iter,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            Node arg = ctx.node().right().c0().left();
            Node body = ctx.node().right().c0().scope();
            bool b = true;
            do_iter(ctx,ptr,body,arg.c0(),(arg.children().length()>1?arg.c1():deadptr),true,[&](){
                if((!is_live(body.owner().value())||!is_live(body.owner().value().data_ptr()))&&body.children().length()==1) {
                    body.owner().value(body.children()[0].value());
                }
                if(!body.owner().getBool()) {
                    col.removeAt(arg.c0().value().data_ptr().sidx);
                }
                return true;
            });
            ctx.node().value().set((void*)&ptr);
        });


        auto do_cells = [this,YAPA_level,is_indirect](Context& ctx, Ptr& ptr, Node body, Node key, Node element, Node index){
            Col& col = resolve_YAPA_ptr(ptr, YAPA_level);
            
            uint32_t i = 0;
            uint32_t* i_ptr = &i;
            if(is_live(index)) {
                if(index.value().type()==duck_id) {
                    index.value().retype(int_id,4); 
                    index.value().set((void*)&i);
                }
                i_ptr = (uint32_t*)index.value().get();
                *i_ptr = 0;
            }
            list<CCol*> cells = col.allCells();
            while(*i_ptr < cells.length()) {
                CCol* cell = cells[*i_ptr];
                ptr[YAPA_level] = cell->index;
                if(is_live(key)) {
                    if(key.value().type()!=cell->tag) {
                        key.value().retype(cell->tag,size_of(cell->tag));
                    }
                    key.value().data_ptr().sidx=0; //Kludge because it's 10:30pm and I have no clue whose descending it!
                    //is_ptr_alias(cell->tag)&&cell->tag!=ptr_id <- since subtype can't be derived we can't do the is_ptr_alias lookup, only strings here
                    if(cell->tag==string_id) {
                        Col& keycol = resolve_to_col(resolve_ticket(key,1,char_id,key));
                        keycol.clear(); keycol.QCol::push(cell->storage,cell->size); 
                    } else {
                        key.set(cell->storage);
                    }

                    // if(key.value().type()==string_id) {
                    //     resolve_string_ticket(key) = ((QString&)*cell).to_std();
                    // } else {
                    //     key.value().retype(string_id,sizeof(Ptr));
                    //     key.value().data_ptr().sidx=0; //Kludge because it's 10:30pm and I have no clue whose descending it!
                    //     resolve_string_ticket(key) = ((QString&)*cell).to_std();
                    // }   
                }
                if(is_live(element)) {
                    element.value().data_ptr().sidx=0; //Kludge because it's 10:30pm and I have no clue whose descending it!
                    switch(YAPA_level) {
                        case 4: {
                            if(element.value().type()==duck_id) {
                                element.value().retype(colcolcol_id,sizeof(Ptr));
                            }
                            element.value().set((void*)&ptr);
                        } break;
                        case 3: {
                            if(element.value().type()==duck_id) {
                                element.value().retype(colcol_id,sizeof(Ptr));
                            }
                            element.value().set((void*)&ptr);
                        } break;
                        case 2: {
                            if(element.value().type()==duck_id) {
                                element.value().retype(ptr_id,sizeof(Ptr));
                            }
                            element.value().set((void*)&ptr);
                        } break;
                        case 1: {
                            if(is_indirect) {
                                element.value().data_ptr(*(Ptr*)resolve_ptr(ptr));
                            } else {
                                element.value().data_ptr(ptr);
                            }
                            element.value().type(element.value().data_col().tag);
                            element.value().size(element.value().data_col().element_size);
                        } break;
                        default: break;
                    }
                }
                uint32_t result = standard_travel_pass(body, ctx.sub());
                if(result > 0) {
                    uint32_t kind = result % 4;
                    if(kind == 2 || kind == 3) {//Break or continue
                        if(result>=4) {
                            result -= 4;//Consume one magnitude
                            ctx.state(result);//And propagate up
                        } 
                        if(kind == 2) {break;} //Otherwise break away
                        (*i_ptr)++;
                        continue;
                    } else { //If it's a return, pass it up
                        ctx.state(result);
                        break;
                    }
                }
                (*i_ptr)++;
            }
        };
        
        overload_type(id,list<std::string>{".'cells'([](any))",".'cells'(function)"}, label+"_CELLS", make_global_value(id,sizeof(Ptr)), [this,do_cells,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" cells");
            Node lambda = ctx.node().right().getNode(0);
            Node args = lambda.children().last();
            do_cells(ctx,ptr,lambda.scope(),deadptr,args.c0(),deadptr);
            ctx.node().value().set((void*)&ptr);
        });
        overload_type(id,list<std::string>{".'cells'([](any,any))",".'cells'(function)"}, label+"_CELLS_KEY", make_global_value(id,sizeof(Ptr)), [this,do_cells,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" cells key");
            Node lambda = ctx.node().right().getNode(0);
            Node args = lambda.children().last();
            do_cells(ctx,ptr,lambda.scope(),args.c0(),args.c1(),deadptr);
            ctx.node().value().set((void*)&ptr);
        });
        overload_type(id,list<std::string>{".'cells'([](any,any,any))",".'cells'(function)"}, label+"_CELLS_KEY_IDX", make_global_value(id,sizeof(Ptr)), [this,do_cells,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" cells key idx");
            Node lambda = ctx.node().right().getNode(0);
            Node args = lambda.children().last();
            do_cells(ctx,ptr,lambda.scope(),args.c0(),args.c1(),args.children()[2]);
            ctx.node().value().set((void*)&ptr);
        });
        overload_type(id,list<std::string>{".'cells'(=>)",".'forEachCell'(=>)",".'eachCell'(=>)"}, label+"_CELLS_EXPR", make_global_value(id,sizeof(Ptr)), [this,do_cells,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" cells expr");
            Node args = ctx.node().right().c0().left();
            do_cells(ctx,ptr,ctx.node().right().c0().scope(),args.c0(),(args.children().length()>1?args.c1():deadptr),(args.children().length()>2?args.children()[2]:deadptr));
            ctx.node().value().set((void*)&ptr);
        });
        overload_type(id,list<std::string>{".'keys'(=>)"}, label+"_KEYS_EXPR", make_global_value(id,sizeof(Ptr)), [this,do_cells,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" cells expr");
            Node args = ctx.node().right().c0().left();
            do_cells(ctx,ptr,ctx.node().right().c0().scope(),args.c0(),deadptr,(args.children().length()>1?args.c1():deadptr));
            ctx.node().value().set((void*)&ptr);
        });
        
        overload_type(id,".'clear'",label+"_CLEAR",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" add");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            col.clear(); col.cells.clear();
        });

        overload_type(id,list<std::string>{".'split'(any)",".'split'(any(...))"},label+"_SPLIT",make_global_value(collection_id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" split");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
        
            uint32_t esize = col.element_size;
            uint32_t tag = col.tag;
            uint32_t len = col.length();
        
            Ptr lp = ctx.node().left().value().data_ptr();
            Ptr rp = ctx.node().right().c0().value().data_ptr();
        
            Ptr colptr = resolve_ticket(ctx.node(),sizeof(Ptr),id);
            uint32_t last = 0;
            uint32_t index = 0;
            while(last<len) {
                uint32_t width = 0;
                uint32_t at = find(lp,rp,last,0,&width);
                CHECK_ERROR("Failure during find in split");
                bool finished = at==UINT32_MAX;
        
                if(finished) {
                    at = len;
                } else if(width==0) {
                    throw_error("Zero width delimiter in split");
                    return;
                }
        
                if(index>=resolve_to_col(colptr).length()) {
                    resize_col(colptr,index+1);
                }
                Ptr out = *(Ptr*)resolve_to_col(colptr).get(index);
        
                if(!is_live(out)||!is_owning(out)) { //Yes these are reduntent in the current model but I want to be safe in case I change this
                    out = get_ticket(colptr,esize,tag);
                    resolve_to_col(colptr).set(index,(void*)&out);
                }
        
                assign_range(out,ptr,last,at);
                CHECK_ERROR("Failure during range assignment in split");
                index++;
        
                if(finished) break;
                last = at+width;
            }
            resize_col(colptr,index);
        });

        overload_type(id,list<std::string>{".'split'(any,=>)",".'split'(any(...),=>)"},label+"_SPLIT_EXPR",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" split");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
        
            uint32_t esize = col.element_size;
            uint32_t tag = col.tag;
            uint32_t len = col.length();
        
            Ptr lp = ctx.node().left().value().data_ptr();
            Ptr rp = ctx.node().right().c0().value().data_ptr();


            Node arg = ctx.node().right().c1().left();
            Node body = ctx.node().right().c1().scope();

            Node element = arg.c0();
            Node index = deadptr;
            if(arg.children().length()>1) {index=arg.c1();}
            if(element.value().type()==duck_id) {
                element.value().retype(id,sizeof(Ptr));
            }

            uint32_t  i = 0;
            uint32_t* i_ptr = &i;;
            if(is_live(index)) {
                if(index.value().type()==duck_id) {
                    index.value().retype(int_id,size_of(int_id));
                    index.value().set((void*)&i);
                }
                i_ptr = (uint32_t*)index.value().get();
                *i_ptr = 0;
            }
            Ptr out = resolve_ticket(element,esize,tag);
            CHECK_ERROR("Failure resolving split argument ticket");
        
            uint32_t last = 0;
            while(last<len) {
                uint32_t width = 0;
                uint32_t at = find(lp,rp,last,0,&width);
                CHECK_ERROR("Failure during find in split");
                bool finished = at==UINT32_MAX;
        
                if(finished) {
                    at = len;
                } else if(width==0) {
                    throw_error("Zero width delimiter in split");
                    return;
                }
                assign_range(out,ptr,last,at);
                CHECK_ERROR("Failure during range assignment in split");
                last = finished ? len : at+width;
                uint32_t result = standard_travel_pass(body,ctx.sub());
                if(result > 0) {
                    uint32_t kind = result % 4;
                    if(kind == 2 || kind == 3) {//Break or continue
                        if(result>=4) {
                            result -= 4;//Consume one magnitude
                            ctx.state(result);//And propagate up
                        } 
                        if(kind == 2) {break;} //Otherwise break away
                        (*i_ptr)++;
                        continue;
                    } else { //If it's a return, pass it up
                        ctx.state(result);
                        break;
                    }
                }
                (*i_ptr)++;
                if(finished) break;
            }
            ctx.node().value().set((void*)&ptr);
        });


        overload_type(id,list<std::string>{".'substr'(any)", ".'substr'(any,any)",".'subsect'(any)", ".'subsect'(any,any)"},label+"_SUBSECT",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" subsect");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t len = col.length();
            Ptr ticket = resolve_ticket(ctx.node(),col.element_size,col.tag);
            uint32_t from = ctx.node().right().getInt(0);
            if(from>len) {throw_error("Subsect from ",from," out of bounds for len ",len); resize_col(ticket,0);return;}
            uint32_t to = col.length();
            if(to==UINT32_MAX){resize_col(ticket,0); return;}
            if(ctx.node().right().children().length()>1) {
                uint32_t count = ctx.node().right().getInt(1);
                if(count>len-from) {
                    throw_error("Subsect count ",count," out of bounds when combined with from ",from," for len ",len);
                    resize_col(ticket,0);
                    return;
                }
                to = from+count;
            }
            assign_range(ticket,ptr,from,to);
        });
        overload_type(id,list<std::string>{".'slice'(any,any)"},label+"_SLICE",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" slice");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            uint32_t from = ctx.node().right().getInt(0);
            uint32_t to = ctx.node().right().getInt(1);
            assign_range(resolve_ticket(ctx.node(),col.element_size,col.tag),ptr,from,to);
        });
        overload_type(id,list<std::string>{".'slice'(any,any,any)",".'slice'(any(...),any,any)"},label+"_FIND_AND_SLICE",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" find and slice");
            Ptr lp  = ctx.node().left().value().data_ptr();
            Ptr rp = ctx.node().right().c0().value().data_ptr();
            uint32_t section_width = 0;
            uint32_t from = find(lp,rp,0,ctx.node().right().getInt(1),&section_width);
            uint32_t to = find(lp,rp,0,ctx.node().right().getInt(2));
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            CHECK_ERROR("Failure during find and slice");
            if(from==UINT32_MAX) {throw_error("First delimier could not be found in range for find and slice"); return;}
            if(to==UINT32_MAX) {to = col.length();}
            if(from>to) {throw_error("Invalid range for find and slice: ",from,"->",to); return;}
            from+=section_width;
            if(from>to) {from=to;}
            assign_range(resolve_ticket(ctx.node(),col.element_size,col.tag),ptr,from,to);
        });
        overload_type(id,list<std::string>{".'find'(any)", ".'find'(any,any)", ".'find_from'(any,any)", ".'find'(any,any,any)",".'find'(any(...))", ".'find'(any(...),any)", ".'find_from'(any(...),any)", ".'find'(any(...),any,any)"},label+"_FIND",make_global_value(int_id,4),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" find");
            Ptr lp  = ctx.node().left().value().data_ptr();
            Ptr rp = ctx.node().right().c0().value().data_ptr();
            uint32_t foundat = 0;
            uint32_t from = 0; if(ctx.node().right().children().length()>1) {from = ctx.node().right().getInt(1);}
            uint32_t nth = 0; if(ctx.node().right().children().length()>2) {nth = ctx.node().right().getInt(2);}
            foundat = find(lp,rp,from,nth);
            CHECK_ERROR("Error in find");
            ctx.node().value().set((void*)&foundat);
        });
        overload_type(id,list<std::string>{".'find_nth'(any,any)",".'find_nth'(any,any,any)",".'find_nth'(any(...),any)",".'find_nth'(any(...),any,any)"},label+"_FIND_NTH",make_global_value(int_id,4),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" find_nth");
            Ptr lp  = ctx.node().left().value().data_ptr();
            Ptr rp = ctx.node().right().c0().value().data_ptr();
            uint32_t foundat = 0;
            uint32_t nth = 0; if(ctx.node().right().children().length()>1) {nth = ctx.node().right().getInt(1);}
            uint32_t from = 0; if(ctx.node().right().children().length()>2) {from = ctx.node().right().getInt(2);}
            foundat = find(lp,rp,from,nth);
            CHECK_ERROR("Error in find_nth");
            ctx.node().value().set((void*)&foundat);
        });

        overload_type(id,".'print_lock_state'",label+"_PRINT_LOCK_STATE",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            print("Lock state: ",(uint32_t)col.live.load());
        });
        overload_type(id,".'clear_lock'",label+"_CLEAR_LOCK",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            col.live.store(0);
        });
        overload_type(id,".'clear_all_locks'",label+"_CLEAR_ALL_LOCKS",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            clear_all_col_locks(col);
        });

        overload_type(id,".'unlock'",label+"_UNLOCK",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" unlock");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            col.unlock();
        });
        overload_type(id,".'try_lock'",label+"_TRY_LOCK",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_lock");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            bool b = false;
            b = col.try_lock();
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,".'try_lock'(float)",label+"_TRY_LOCK_TIME",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_lock time");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            bool b = false;
            float wait = ctx.node().right().getFloat(0);
            b = col.try_lock(wait);
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,".'try_lock_forever'",label+"_TRY_LOCK_FOREVER",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_lock_forever");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            bool b = col.try_lock_forever();
            ctx.node().value().set((void*)&b);
        });

        overload_type(id,".'try_lock_then'",label+"_TRY_LOCK_THEN",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_lock");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            if(is_live(ctx.node().right().scope())) {
                if(col.try_lock()) {
                    standard_travel_pass(ctx.node().right().scope(),ctx.sub());
                    resolve_YAPA_ptr(ptr,YAPA_level).unlock();
                }
            } else {
                throw_error("Try lock then was not provided with any scope");
            }   
        });
        overload_type(id,".'try_lock_forever_then'",label+"_TRY_LOCK_FORVER_THEN",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_lock_forever");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            if(is_live(ctx.node().right().scope())) {
                if(col.try_lock_forever()) {
                    standard_travel_pass(ctx.node().right().scope(),ctx.sub());
                    resolve_YAPA_ptr(ptr,YAPA_level).unlock();
                }
            } else {
                throw_error("Try lock forever then was not provided with any scope");
            }   
        });
        overload_type(id,".'try_read_then'",label+"_TRY_READ_THEN",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_red");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            if(is_live(ctx.node().right().scope())) {
                if(col.try_read()) {
                    standard_travel_pass(ctx.node().right().scope(),ctx.sub());
                    resolve_YAPA_ptr(ptr,YAPA_level).unlock();
                }
            } else {
                throw_error("Try read then was not provided with any scope");
            }   
        });
        overload_type(id,".'try_read_forever_then'",label+"_TRY_READ_FORVER_THEN",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_lock_forever");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            if(is_live(ctx.node().right().scope())) {
                if(col.try_read_forever()) {
                    standard_travel_pass(ctx.node().right().scope(),ctx.sub());
                    resolve_YAPA_ptr(ptr,YAPA_level).unlock();
                }
            } else {
                throw_error("Try read forever then was not provided with any scope");
            }   
        });

        overload_type(id,".'try_read'",label+"_TRY_READ",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_read");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            bool b = false;
            b = col.try_read();
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,".'try_read'(float)",label+"_TRY_READ_TIME",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_read");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            bool b = false;
            float wait = ctx.node().right().getFloat(0);
            b = col.try_read(wait);
            ctx.node().value().set((void*)&b);
        });
        overload_type(id,".'try_read_forever'",label+"_TRY_READ_FOREVER",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" try_red_forever");
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            bool b = col.try_read_forever();
            ctx.node().value().set((void*)&b);
        });

        if(YAPA_level==3) {
            overload_type(id,".'acquire'",label+"_ACQUIRE",make_global_value(bool_id),[this,id,YAPA_level](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" acquire");
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in acquire");
                bool b = acquire_subunit(&subunit);
                ctx.node().value().set((void*)&b);
            });

            overload_type(id,".'save'",label+"_SAVE",deadptr,[this,id,YAPA_level](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" save");
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in save");
                save_subunit(&subunit);
            });
            overload_type(id,".'bounce'",label+"_BOUNCE",deadptr,[this,id,YAPA_level](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" bounce");
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in bounce");
                bounce_subunit(&subunit);
            });
            overload_type(id,".'load'",label+"_LOAD",deadptr,[this,id,YAPA_level](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" load");
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in load");
                load_subunit(&subunit);
            });
            overload_type(id,".'reload'",label+"_RELOAD",deadptr,[this,id,YAPA_level](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" reload");
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in reload");
                load_subunit(&subunit,true);
            });
        }

        overload_type(id,".'adopt'(any)",label+"_ADOPT",deadptr,[this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid Ptr for "+labels[id]+" adopt");
            ColColCol& subunit = resolve_to_subunit(ptr);
            CHECK_ERROR("Failed to resolve Ptr to subunit in adopt");
            Ptr& adoptee = ctx.node().right().getPtr(0);
            CHECK_ERROR("Failed to resolve right Ptr to subunit in adopt");
            if(adoptee.cachelevel==3) adoptee.cache  = &subunit;
        });

        if(YAPA_level>1) {
            overload_type(id,list<std::string>{".'add'", ".'add'(...)"},label+"_ADD",get_value,[this,id,YAPA_level,is_indirect](Context& ctx){
                if(YAPA_sub_process(ctx,id)) return;
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" add");
                Col& col = resolve_YAPA_ptr(ptr,YAPA_level);

                //Infer the label and type
                Node args = ctx.node().right();
                Ptr label = deadptr;
                Value typeval = deadptr;
                uint32_t tag = 0;
                for(int i=0;i<2;i++) {
                    if(args.children().length()<=i) break;
                    Node arg = args.children()[i];
                    if(arg.type()==arg.value().type()) { 
                        typeval = arg.value();
                    } else {
                        if(arg.value().type()==string_id) {
                            label = arg.getPtr();
                        } else if(arg.value().type()==int_id) {
                            tag = arg.getInt();
                        }
                    }
                }
                CHECK_ERROR("Bad args for add in "+labels[id]+" add");
                Ptr p = ptr;
                YAPA_add(YAPA_level,id,is_indirect,ctx,ptr,p,tag,label,typeval);
                ctx.node().value().set((void*)&p);
            });
        } else {
            overload_type(id,".'retype'(any)",label+"_RETYPE",make_global_value(id,sizeof(Ptr)),[this,id,YAPA_level](Context& ctx){
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                Ptr ptr = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid Ptr for "+labels[id]+" retype");
                Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
                Value val = ctx.node().right().c0().value();
                col.tag = val.type();
                col.element_size = val.size();
                ctx.node().value().set((void*)&ptr);
            });
        }

        if(is_indirect) {
            overload_type(id,list<std::string>{".'recycle'"}, label+"_RECYCLE",deadptr,[this,id,YAPA_level](Context& ctx){
                if(YAPA_sub_process(ctx,id)) return;
                Col& col = resolve_YAPA_ptr(ctx.node().getPtr(0),YAPA_level);
                for(int i=0;i<col.length();i++) {
                    Col& subcol = resolve_to_col(*(Ptr*)col[i]);
                    if(is_ptr_alias(subcol.tag)) {
                        for(int n=0;n<subcol.length();n++) {
                            recycle_column(*(Ptr*)subcol[n]);
                        }
                    }
                    recycle_column(*(Ptr*)col[i]);
                }
                //recycle_column(ctx.node().getPtr(0));
            });
        }

        overload_type(id,list<std::string>{".'fields'"}, label+"_FIELDS", make_global_value(ptr_id,sizeof(Ptr),0,int_id,4), [this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            Ptr p = resolve_ticket(ctx.node(),4,int_id);
            resolve_to_col(p).clear();
            for(int i=ptr.cachelevel-1;i>=0;i--) {
                uint32_t field = ptr[i+1];
                resolve_to_col(p).push((void*)&field);
            }
            if(resolve_overload(ctx.root())) {
                mark_and_skip(ctx);
            }
        });



        overload_type(id,list<std::string>{".'info'"}, label+"_INFO", make_global_value(string_id,sizeof(Ptr)), [this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            resolve_string_ticket(ctx.node()) = subunit_info((ColColCol&)col);
        });

        overload_type(id,list<std::string>{".'clone'"}, label+"_CLONE", make_global_value(id,sizeof(Ptr)), [this,id,YAPA_level](Context& ctx){
            if(YAPA_sub_process(ctx,id)) return;
            Ptr& ptr = ctx.node().getPtr(0);
            Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            Ptr p = get_ticket(ptr,ctx.node().value().size(),ctx.node().value().type());

            Col& dest = resolve_to_col(p);
            Col& src = resolve_to_col(ptr);
            dest.clear(); dest.resize(src.size);
            dest.tag = src.tag; dest.element_size = src.element_size; dest.specialization = src.specialization;
            dest.cells = src.cells;
            memcpy(dest.storage,src.storage,src.size);

            ctx.node().value().set((void*)&p);
        });

        return id;

        // r_handlers[length_overload_id] = [this](Context& ctx){
        //     if(ctx.root().type()==equals_id) {
        //         Node new_qual = make_node(length_relation_qual);
        //         new_qual.value(ctx.node().left().value());
        //         ctx.root().left().value().quals().push(new_qual);
        //     }
        // };
    }

    uint32_t Acorn_Script::make_YAPA_type(const std::string& label, uint32_t YAPA_level, bool is_indirect) {
        uint32_t id = make_type(label,sizeof(Ptr));
        register_ptr_alias(id);
        value_printers[id] = [this](Context& ctx){Ptr p = *(Ptr*)ctx.value().get(); ctx.source(Ptr_to_string(p,p.cachelevel));};
        register_YAPA_type(label,YAPA_level,id,is_indirect);
        return id;
    }

    uint32_t Acorn_Script::init_adjacency_type() {
        uint32_t id = 0; //make_YAPA_type("Adjacency",1,false);

        // add_function("add_binding_qual",[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     uint32_t qid = add_qual(ctx.node().getString(0).to_std());
        //     x_handlers[to_prefix_id(qid)] = [this](Context& ctx){
        //         standard_process(ctx,ctx.qual().type());
        //     };
        // });

        // uint32_t rprint_id = add_function("rprint",[this](Context& ctx){});
        // r_handlers[rprint_id] = [this](Context& ctx){
        //     print(ctx.node().c0().name());
        // };

        // r_handlers[to_prefix_id(length_relation_qual)] = [this](Context& ctx){
        //     if(ctx.node().type()==labels_lookup["Ptr_IDXGET"]) {
        //         if(ctx.qual().value()==ctx.node().left().value()) {
        //             throw_error("Violated length relation, ",node_info(ctx.node())," is defined by the length of the container it is attempting to index");
        //         }
        //     }
        // };

        // x_handlers[to_prefix_id(offset_qual)] = [this](Context& ctx){
        //     if(ctx.node().type()==labels_lookup["Ptr_GET"]) {
        //         if(ctx.node().getInt()<0||ctx.node().getInt()>=resolve_to_col(ctx.qual().getPtr()).length()) {
        //             throw_error("Retrived offset is out of bounds for offset qual");
        //         }
        //     }
        //     if(ctx.node().type()==labels_lookup["Ptr_INIT"]) {
        //         Col& nums = resolve_to_col(ctx.node().getPtr());
        //         for(int i=0;i<nums.length();i++) {
        //             int num = *(int*)nums[i];
        //             if(num<0||num>=resolve_to_col(ctx.qual().getPtr()).length()) {
        //                 throw_error("Retrived offset ",num," is out of bounds for offset qual during initilization");
        //             }
        //         }
        //     }
        // };

        //In make_YAPA_type:
            // overload_type(id,".'validate_offests_and_lock'(any)",label+"_EXPR_A",deadptr,[this,id,YAPA_level](Context& ctx){
            //     uint32_t old_type = ctx.node().type();
            //     standard_sub_process(ctx);
            //     if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
            //     Ptr ptr = ctx.node().getPtr(0);
            //     CHECK_ERROR("Invalid Ptr for "+labels[id]+" add");
            //     Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            //     if(col.tag!=int_id) {
            //         throw_error("A validator must be a col of int offsets");
            //     } else {
            //         Col& scol = resolve_to_col(ctx.node().right().getPtr(0));
            //         for(int i=0;i<col.length();i++) {
            //             int e = *(int*)col[i];
            //             if(e<0||e>=scol.length()) {
            //                 throw_error("Element ",i," of value ",e," is out of bounds as an offset for column of length ",scol.length());
            //                 return;
            //             }
            //         }
            //         if(scol.live.load()==1) {
            //             scol.unlock();
            //         }
            //         if(!scol.try_lock()) {
            //             throw_error("Unable to acquire a lock in validate_offsets_and_lock");
            //             return;
            //         }
            //         ctx.node().left().value().store(ctx.node().right().getPtr(0));
            //         ctx.node().value(ctx.node().left().value());
            //     }
            // });
            // overload_type(id,".'store_get'(int)",label+"_EXPR_B",make_global_value(duck_id,0),[this,id,YAPA_level](Context& ctx){
            //     uint32_t old_type = ctx.node().type();
            //     standard_sub_process(ctx);
            //     if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
            //     Ptr ptr = ctx.node().getPtr(0);
            //     CHECK_ERROR("Invalid Ptr for "+labels[id]+" add");
            //     Col& col = resolve_YAPA_ptr(ptr,YAPA_level);
            //     int idx = *(int*)col[ctx.node().right().getInt(0)];
            //     Col& scol = ctx.node().left().value().store_col();

            //     if(idx<scol.length()) {
            //         Ptr sptr = ctx.node().left().value().store_ptr();
            //         sptr.sidx = idx;
            //         ctx.node().value().data_ptr(sptr);
            //         sync_value(ctx);
            //     } else {
            //         throw_error("Adjancet index is out of bounds");
            //     }
            // });

            // uint32_t bind_by_id = overload_type(id,".'bind_by'(any,any)",label+"_EXPR_C",make_global_value(duck_id,0),[this,id,YAPA_level](Context& ctx){
            //     uint32_t old_type = ctx.node().type();
            //     standard_sub_process(ctx);
            //     if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                
            //     uint32_t type_tag = ctx.node().right().c0().type();
            //     Ptr bind_to = ctx.node().right().getPtr(1);

            //     Value lval = ctx.node().left().value();
            //     if(lval.has_qual(type_tag)) {
            //         if(lval.get_qual(type_tag).getPtr()==bind_to) {
            //             return;
            //         } else {
            //             lval.get_qual(type_tag).value().set((void*)&bind_to);
            //         }
            //     }
            // });
            // r_handlers[bind_by_id] = [this,YAPA_level,id](Context& ctx){
            //     uint32_t type_tag = ctx.node().right().c0().type();
            //     Value lval = ctx.node().left().value();
            //     Node new_qual =  make_node(type_tag);
            //     new_qual.value(make_value(ptr_id,sizeof(Ptr)));
            //     new_qual.value().set((void*)&deadptr);
            //     lval.quals().push(new_qual);
            // };

            // uint32_t assert_bound_by_id = overload_type(id,".'assert_bound_by'(any)",label+"_EXPR_D",deadptr,[this,id,YAPA_level](Context& ctx){
            // });
            // r_handlers[assert_bound_by_id] = [this,YAPA_level,id](Context& ctx){
            //     uint32_t type_tag = ctx.node().right().c0().type();
            //     if(!ctx.node().left().has_qual(type_tag)) {
            //         throw_error("Node ",node_info(ctx.left(),1)," must be bound by ",labels[type_tag]);
            //     }
            // };
        return id;
    }
}