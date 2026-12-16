#pragma once

#include "../mixos-acorn/Acorn-Compiler.hpp"
#include "../ext/g_lib/core/thread.hpp"

#ifndef __WIN32
    #include <sys/mman.h>
    #include <cerrno>
    #include <cstring>

    #ifdef __APPLE__
        #include <pthread.h>
        #include <libkern/OSCacheControl.h>
    #endif
#endif

namespace Acorn {

    struct Acorn_Script : public virtual Compiler_Unit {
        Acorn_Script(uint16_t _uid) : Unit(_uid) {init();}
        Acorn_Script() {init();}

       
        uint32_t test_id = make_tokenized_keyword("test");
        Stage& n_handlers = reg_stage("naming"); 

        uint32_t init_property_id = reg_id("INIT_PROPERTY");
        
        uint32_t query_id = make_type("Query",sizeof(Ptr));

        uint32_t labels_id = make_tokenized_keyword("labels");

        uint32_t node_block_id = reg_id("node_block");
        uint32_t invoke_stage_id = make_keyword("invoke_stage");
        uint32_t in_id = make_keyword("in");
        uint32_t on_id = make_tokenized_keyword("on");
        uint32_t precompiling_id = reg_id("PRECOMPILING");

        uint32_t ctx_id = make_tokenized_keyword("ctx");
        uint32_t lctx_id = make_tokenized_keyword("lctx");

        uint32_t while_id = make_tokenized_keyword("while");
        uint32_t for_id = make_tokenized_keyword("for");
        uint32_t if_id = make_tokenized_keyword("if");
        uint32_t else_id = make_tokenized_keyword("else");

        uint32_t write_file_id = add_function("write_file",[this](Context& ctx){
            standard_sub_process(ctx);
            string path = (string&)*(Ptr*)ctx.node().children()[0].value().get();
            string contents = (string&)*(Ptr*)ctx.node().children()[1].value().get();
            DEBUG_ONLY(if(ERROR_FLAG){return;})
            writeFile(path.to_std(),contents.to_std());
        });
        void copy_file(const std::string& from, const std::string& to) {
            std::error_code ec;
            std::filesystem::path from_path(from);
            std::filesystem::path to_path(to);
        
            if(std::filesystem::is_directory(to_path)) {
                to_path /= from_path.filename();
            }
        
            std::filesystem::create_directories(to_path.parent_path(), ec);
            std::filesystem::copy_file(from_path, to_path,
                std::filesystem::copy_options::overwrite_existing, ec);
            if(ec) {
                throw_error(red("webcorn:copy_file failed to copy "+from+" to "+to_path.string()+": "+ec.message()));
            }
        }
        uint32_t copy_file_id = add_function("copy_file",[this](Context& ctx){
            standard_sub_process(ctx);
            string from = ctx.node().getString(0);
            string to = ctx.node().getString(1);
            CHECK_ERROR("Error while deriving arguments for file copy");
            copy_file(from.to_std(),to.to_std());
        });
        uint32_t compile_id = make_tokenized_keyword("compile");

        uint32_t live_qual = register_qual_ids("live");
        uint32_t gatekeeper_qual = register_qual_ids("gatekeeper");
        uint32_t assigned_qual = register_qual_ids("assigned");
        uint32_t constant_qual = register_qual_ids("constant");

        uint32_t to_string_id = add_function("to_string",[this](Context& ctx){
            resolve_string_ticket(ctx.node()) = children_to_string(ctx);
        },sizeof(Ptr),string_id);
        uint32_t from_string_id = add_function("from_string",[this](Context& ctx){
            standard_sub_process(ctx);
            string str = ctx.node().getString(0);
            if(ctx.node().children().length()>1) {
                uint32_t type = ctx.node().getInt(1);
                if(type!=0) {
                    uint32_t typesize = size_of(type);
                    if(type==node_id||type==value_id||type==context_id) {typesize=sizeof(Ptr);}
                    CHECK_ERROR("No size found for type in from_string");
                    sync_col(ctx.node().value().data_ptr(),type,typesize);
                    if(type==string_id) {
                        resolve_string_ticket(ctx.node()) = str.to_std();
                        sync_value(ctx);
                        return;
                    } else if(is_immutable_ptr_alias(type)) {
                        Ptr p = string_to_Ptr(str.to_std());
                        ctx.node().value().set((void*)&p);
                        sync_value(ctx);
                        return;
                    } else if(type==int_id) {
                        int n = std::stoi(str.to_std());
                        ctx.node().value().set((void*)&n);
                        sync_value(ctx);
                        return;
                    } else if(type==float_id) {
                        float f = std::stof(str.to_std());
                        ctx.node().value().set((void*)&f);
                        sync_value(ctx);
                        return;
                    } else if(type==bool_id) {
                        bool b = str.to_std()=="true";
                        ctx.node().value().set((void*)&b);
                        sync_value(ctx);
                        return;
                    }
                }
            }
            Node n = compile_literal(str.to_std());
            if(!is_live(n)) {throw_error("from_string failed"); return;}
            assign(ctx.node().value().data_ptr(),n.value().data_ptr(),duck_id,0);
            CHECK_ERROR("Failure in assign during from_string");

            ColColCol& subunit = resolve_to_subunit(n);
            subunit.gen++;
            subunits.free.push(indexof_subunit(subunit.storage)); //<- Make a proper method later
            nuke_subunit(subunit);

            sync_value(ctx);
        },0,duck_id);
        uint32_t to_type_id = make_tokenized_keyword("to_type");
        uint32_t DEBUG_ROOT_id = make_tokenized_keyword("DEBUG_ROOT");

        uint32_t get_ticket_id = add_function("get_ticket",[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ticket = deadptr;
            uint32_t pool = ctx.node().getInt(0);
            if(ctx.node().children().length()==2) {
                Value v = ctx.node().children()[1].value();
                ticket = get_ticket(pool,v.size(),v.type());
                if(is_live(v.data_ptr())) {
                    Col& c = resolve_to_col(ticket);
                    CHECK_ERROR("Ticket did not resolve to a valid col: ",Ptr_as_string(ticket));
                    c.push(v.get());
                }
            } else if(ctx.node().children().length()==3) {
                uint32_t size = ctx.node().getInt(1);
                uint32_t type = ctx.node().getInt(2);
                ticket = get_ticket(pool,size,type);
            }
            ctx.node().value().set((void*)&ticket);
        },sizeof(Ptr),ptr_id);
        uint32_t get_ticket_of_type_id = add_function("get_ticket_of_type",[this](Context& ctx){
            standard_sub_process(ctx);
            uint32_t pool = *(uint32_t*)ctx.node().children()[0].value().get();
            Value v = ctx.node().children()[1].value();
            Ptr ticket = get_ticket(pool,v.size(),v.type());
            ctx.node().value().set((void*)&ticket);
        },sizeof(Ptr),ptr_id);

        void* YAPA_key_data(Node key, uint32_t& size, uint32_t& lookup_type) {
            void* data = nullptr;
            if(is_live(key.value())&&key.value().type()!=0) {
                lookup_type = key.value().type();
                if(is_mutable_ptr_alias(lookup_type)) {
                    Col& ccol = resolve_to_col(key.getPtr());
                    data = ccol.storage;
                    size = ccol.size;
                } else {
                    data = key.value().get();
                    size = key.value().size();
                }
            } else {
                data = key.name().col().storage;
                size = key.name().length();
                lookup_type = identifier_id;
            }
            return data;
        }


        inline Col& resolve_YAPA_ptr(Ptr ptr, uint32_t YAPA_level) {
            switch(YAPA_level) {
                case 1: return resolve_to_col(ptr);
                case 2: return (Col&)resolve_to_pool(ptr);
                case 3: return (Col&)resolve_to_subunit(ptr);
                case 4: return (Col&)resolve_to_unit(ptr);
                case 5: return (Col&)units;
                default: return col1_ref;
            }   
        }

        bool YAPA_sub_process(Context& ctx, uint32_t id);
        void YAPA_init(Ptr push_to, Node node, bool is_indirect);
        void YAPA_add(uint32_t YAPA_level, uint32_t id, bool is_indirect, Context& ctx, Ptr ptr, Ptr& p, uint32_t tag, string label, Value typeval);
        void YAPA_get(uint32_t YAPA_level, uint32_t id, bool is_indirect, Context& ctx, bool key_on_right, bool error_on_key_not_found, bool use_indexes = true);

        list<list<uint32_t>> prep_YAPA_directory() {
            list<list<uint32_t>> to_return;
            for(int i=0;i<5;i++) {
                list<uint32_t> sub;
                to_return.push(sub);
            }
            return to_return;
        }
        list<list<uint32_t>> YAPAs = prep_YAPA_directory();
        map<uint32_t,bool> is_YAPA_indirect;
        uint32_t register_YAPA_type(const std::string& label, uint32_t YAPA_level, uint32_t id, bool is_indirect = false);

        uint32_t make_YAPA_type(const std::string& label, uint32_t YAPA_level, bool is_indirect);

        uint32_t offset_qual = add_qual("offset_qual",sizeof(Ptr));
        uint32_t length_relation_qual = add_qual("length_relation_qual");

        uint32_t ptr_as_YAPA_id = register_YAPA_type("Ptr",1,ptr_id);
        uint32_t colcol_as_YAPA_id = register_YAPA_type("ColCol",2,colcol_id);
        uint32_t colcolcol_as_YAPA_id = register_YAPA_type("ColColCol",3,colcolcol_id);
        uint32_t ptrcolcolcol_as_YAPA_id = register_YAPA_type("PtrColColCol",4,subunit_id);
        uint32_t string_as_YAPA_id = register_YAPA_type("string",1,string_id);
        uint32_t collection_as_YAPA_id = register_YAPA_type("collection",1,collection_id);
        uint32_t header_as_YAPA_id = register_YAPA_type("Header",2,header_id);

        uint32_t ribbon_id = make_YAPA_type("Ribbon",1,true);
        uint32_t object_id = make_YAPA_type("Object",1,true);
        uint32_t tobject_id = make_YAPA_type("TObject",1,true); bool made_group_mutable = register_mutable_ptr_alias(tobject_id); bool made_tobject_retyping = register_retypes_on_recursive_assign(tobject_id);
        uint32_t record_id = make_YAPA_type("Record",1,true); bool made_record_mutable = register_mutable_ptr_alias(record_id);

        uint32_t unit_id = make_YAPA_type("Unit",5,false);

        uint32_t init_adjacency_type();
        uint32_t adjacency_id = init_adjacency_type();

           


        // uint32_t c3_header_id = overload_type(colcolcol_id,list<std::string>{".'header'",".'header'(int)"},"ColColCol_HEADER",make_value(header_id,sizeof(Ptr)),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     Ptr ptr = ctx.node().getPtr(0);
        //     ColColCol& col = resolve_to_subunit(ptr);

        //     int nth = 0;
        //     if(ctx.node().right().children().length()==1) {
        //         nth = ctx.node().right().getInt(0);
        //     }

        //     int pool_at = getpool(col,headerpool_id,nth);
        //     if(pool_at==-1) {
        //         ColCol header; header.tag = headerpool_id;
        //         if(col.empty()) {
        //             ptr.pool = 0;
        //             col.push(header);
        //         } else {
        //             ptr.pool = 1;
        //             insert_pools(col,{&header},1);
        //         }
        //     } else {
        //         ptr.pool = pool_at;
        //     }
        //     if(pool_at==-1) { //If newely created give it a ribbon
        //         Header header(ptr);
        //         header.add_ribbon();
        //     }
        //     ctx.node().value().set((void*)&ptr);
        // });

        // uint32_t string_append_id = reg_id("STRING_APPEND");
        uint32_t string_find_from_id = reg_id("STRING_FIND_FROM");


        uint32_t utypes_id = add_function("utypes",[this](Context& ctx){
            Ptr p(&types,0,0,0); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),colcolcol_id);
        uint32_t usubunits_id = add_function("usubunits",[this](Context& ctx){
            Ptr p((uint32_t)uid,0,0,0,0); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),subunit_id);
        uint32_t uunits_id = add_function("uunits",[this](Context& ctx){
            Ptr p((uint32_t)0,0,0,0,0); ctx.node().value().set((void*)&p);
        },sizeof(Ptr),unit_id);
        // uint32_t create_pool_id = add_function("create_pool",[this](Context& ctx){
        //     Ptr p(uid,(uint32_t)types.length(),0,0);
        //     ColCol new_pool; types.push(new_pool);
        //     ctx.node().value().set((void*)&p);
        // },sizeof(Ptr),colcol_id);
        // uint32_t create_pool_at_id = add_function("create_pool_at",[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     uint32_t at = ctx.node().getInt(0);
        //     Ptr p(uid,at,0,0);
        //     ColCol new_pool; insert_pools(types,{&new_pool},at);
        //     ctx.node().value().set((void*)&p);
        // },sizeof(Ptr),colcol_id);

        uint32_t load_subunit_id = add_function("load_subunit",[this](Context& ctx){
            standard_sub_process(ctx);
            string label = ctx.node().getString(0);
            CHECK_ERROR("No label provided for load_subunit");
            Ptr p = load_subunit(label.to_std());
            CHECK_ERROR("Error while trying to load subunit");
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),colcolcol_id);
        uint32_t reload_subunit_id = add_function("reload_subunit",[this](Context& ctx){
            standard_sub_process(ctx);
            string label = ctx.node().getString(0);
            CHECK_ERROR("No label provided for reload_subunit");
            Ptr p = load_subunit(label.to_std(),true);
            CHECK_ERROR("Error while trying to reload subunit");
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),colcolcol_id);
        uint32_t save_subunit_id = add_function("save_subunit",[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr p = ctx.node().getPtr(0);
            ColColCol& sub = resolve_to_subunit(p);
            save_subunit(&sub);
        });
        uint32_t acquire_id = add_function("acquire",[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("No subunit provided for acquire");
            if(is_live(ctx.node().scope())) {
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in acquire");
                if(acquire_subunit(&subunit)) {
                    standard_travel_pass(ctx.node().scope(),ctx.sub());
                    subunit.unlock();
                }
            } else {
                throw_error("script:acquire was not provided with any scope");
            }   
        });
        uint32_t read_acquire_id = add_function("read_acquire",[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("No subunit provided for read_acquire");
            if(is_live(ctx.node().scope())) {
                ColColCol& subunit = resolve_to_subunit(ptr);
                CHECK_ERROR("Failed to resolve Ptr to subunit in read_acquire");
                if(read_acquire_subunit(&subunit)) {
                    standard_travel_pass(ctx.node().scope(),ctx.sub());
                    subunit.unlock();
                }
            } else {
                throw_error("script:read_acquire was not provided with any scope");
            }   
        });


        uint32_t break_id = add_function("break",[this](Context& ctx){
            ctx.state(2);
        });
        uint32_t continue_id = add_function("continue",[this](Context& ctx){
            ctx.state(3);
        });

        uint32_t suspend_unit_id = add_function("suspend_unit",[this](Context& ctx){print("Suspended unit"); suspend();});
        uint32_t thread_sleep_id = add_function("thread_sleep",[this](Context& ctx){std::this_thread::sleep_for(std::chrono::milliseconds(100));});
        uint32_t unit_sleep_id = add_function("unit_sleep",[this](Context& ctx){types.live = false;});
        uint32_t unit_wake_id = add_function("unit_wake",[this](Context& ctx){types.live = true;});
        uint32_t unit_index_id = add_function("unit_index",[this](Context& ctx){ctx.node().value().set((void*)&types.index);},4,int_id);
        uint32_t unit_uid_id = add_function("unit_uid",[this](Context& ctx){uint32_t tuid = (uint32_t)uid; ctx.node().value().set((void*)&tuid);},4,int_id);
        uint32_t unit_setindex_id = add_function("unit_setindex",[this](Context& ctx){int idx = *(int*)ctx.node().children()[0].value().get(); types.index=idx;});
        uint32_t unit_label_id = add_function("unit_label",[this](Context& ctx){string s = resolve_string_ticket(ctx.node()); s = types.label.to_std();},sizeof(Ptr),string_id);
        uint32_t unit_shutdown_flag = add_function("unit_shutdown_flag",[this](Context& ctx){ctx.node().value().set((void*)&SHUTDOWN_FLAG);},1,bool_id);
        uint32_t unit_logall_flag = add_function("unit_logall",[this](Context& ctx){log_all_process = true;});
        uint32_t unit_lognot_flag = add_function("unit_lognot",[this](Context& ctx){log_all_process = false;});

        uint32_t unit_date_id = add_function("unit_date",[this](Context& ctx){
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm* tm = std::localtime(&t);
            char buf[64];
            std::strftime(buf, sizeof(buf), "%Y-%m-%d", tm);
            string s = resolve_string_ticket(ctx.node());
            s = std::string(buf);
        },sizeof(Ptr),string_id);
        
        uint32_t unit_time_id = add_function("unit_time",[this](Context& ctx){
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm* tm = std::localtime(&t);
            char buf[64];
            std::strftime(buf, sizeof(buf), "%H:%M:%S", tm);
            string s = resolve_string_ticket(ctx.node());
            s = std::string(buf);
        },sizeof(Ptr),string_id);

        uint32_t unit_standard_time_id = add_function("unit_standard_time",[this](Context& ctx){
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm* tm = std::localtime(&t);
            char buf[64];
            std::strftime(buf, sizeof(buf), "%a, %b %e, %I:%M %p", tm);
            std::string result(buf);
            auto pos = result.find("  ");
            if(pos != std::string::npos) result.erase(pos, 1);
            string s = resolve_string_ticket(ctx.node());
            s = result;
        },sizeof(Ptr),string_id);
        
        uint32_t unit_time_precise_id = add_function("unit_time_precise",[this](Context& ctx){
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm* tm = std::localtime(&t);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) % 1000;
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d.%03lld",
                tm->tm_hour, tm->tm_min, tm->tm_sec, (long long)ms.count());
            string s = resolve_string_ticket(ctx.node());
            s = std::string(buf);
        },sizeof(Ptr),string_id);

        uint32_t unit_timestamp_id = add_function("unit_timestamp",[this](Context& ctx){
            uint32_t ts = (uint32_t)std::time(nullptr);
            string s = resolve_string_ticket(ctx.node());
            s = std::to_string(ts);
        },sizeof(Ptr),string_id);
        uint32_t unit_precise_timestamp_id = add_function("unit_precise_timestamp",[this](Context& ctx){
            auto now = std::chrono::system_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
            string s = resolve_string_ticket(ctx.node());
            s = std::to_string(ms);
        },sizeof(Ptr),string_id);

        uint32_t header_ribbonT_id = overload_type(header_id,list<std::string>{".'ribbonT'",".'ribbonT'(string)"},"HEADER_RIBBONT",make_global_value(header_id,sizeof(Ptr)),[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid ptr in header ribbon");
            std::string ribbon_label = "";
            if(!ctx.node().right().children().empty()) {
                string gotstr = ctx.node().right().getString(0);
                CHECK_ERROR("Invalid string in header ribbon");
                ribbon_label = gotstr.to_std();
            }
            if(ribbon_label.empty()) {
                ptr.idx = 0;
            } else {
                Header header(ptr); 
                if(header.col().hasKey(ribbon_label)) {
                    ptr.idx = header.col().getidx(ribbon_label.data(),ribbon_label.size());
                } else {
                    ptr.idx = header.add_ribbon(ribbon_label);
                }
            }
            Header header(ptr);
            Node scope = ctx.node().right().scope();
            if(!is_live(scope)) {
                scope = ctx.node().scope();
            }
            if(is_live(scope)) {
                standard_travel_pass(scope,ctx.sub());
                std::string label = "";
                for(int i=0;i<scope.children().length();i++) {
                    Node c = scope.children()[i];
                    if(i%2==0) {label = c.getString().to_std();}
                    else {
                        if(is_live(c.value())&&c.value().type()==string_id) {
                            header.putString(label,c.getString().to_std());  
                        } else if(c.type()==group_id) {
                            if(!c.children().empty()) {
                                Ptr ticket = get_ticket(ptr,c.c0().value().size(),c.c0().value().type());
                                if(c.c0().type()!=c.c0().value().type()) { //Check if it's just a type identifer like [char] vs a list of elements
                                    for(int e=0;e<c.children().length();e++) {
                                        resolve_to_col(ticket).push(c.get(e));
                                    }
                                }
                                resolve_to_col(ptr).put(label,(void*)&ticket,string_id);
                            }
                        }
                    }  
                    CHECK_ERROR("Error while processing term ",node_basic_info_with_children_and_position(c)," in ribbonT");              
                }
            }
            ctx.node().value().set((void*)&ptr);
        });

        uint32_t header_ribbon_id = overload_type(header_id,list<std::string>{".'ribbon'",".'ribbon'(string)"},"HEADER_RIBBON",make_global_value(header_id,sizeof(Ptr)),[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid ptr in header ribbon");
            std::string ribbon_label = "";
            if(!ctx.node().right().children().empty()) {
                string gotstr = ctx.node().right().getString(0);
                CHECK_ERROR("Invalid string in header ribbon");
                ribbon_label = gotstr.to_std();
            }
            if(ribbon_label.empty()) {
                ptr.idx = 0;
            } else {
                Header header(ptr); 
                if(header.col().hasKey(ribbon_label)) {
                    ptr.idx = header.col().getidx(ribbon_label.data(),ribbon_label.size());
                } else {
                    ptr.idx = header.add_ribbon(ribbon_label);
                }
            }
            ctx.node().value().set((void*)&ptr);
        });
        uint32_t header_ribbons_id = overload_type(header_id,".'ribbons'","HEADER_RIBBONS",make_global_value(ptr_id,sizeof(Ptr),0,ptr_id,sizeof(Ptr)),[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid ptr in header ribbons");
            if(ctx.node().value().data_col().empty()||!is_live(ctx.node().getPtr())) {
                Ptr ticket = get_ticket(ptr,sizeof(Ptr),ptr_id);
                ctx.node().value().set((void*)&ticket);
            }
            Col& data = resolve_to_col(ctx.node().getPtr());
            data.clear(); data.cells.clear(); //Later I can do some caching, but for now it's not really going to save any performance over correctness

            list<CCol*> ordered = resolve_to_pool(ptr).allCells(); 
            for(CCol* cell : ordered) {
                Ptr rbn_ptr = ptr;
                rbn_ptr.idx = cell->index;
                std::string tpr((const char*)cell->storage, cell->size);
                data.put(tpr, (void*)&rbn_ptr, string_id);
            }
        });

        uint32_t header_col_id = overload_type(header_id,".'col'","HEADER_COL",make_global_value(colcol_id,sizeof(Ptr)),[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid ptr in header col");
            ctx.node().value().set((void*)&ptr);
        });
        uint32_t header_getString_id = overload_type(header_id,list<std::string>{".'getString'",".'getString'(string)",".'getString'(string, string)"},"HEADER_GETSTRING",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid ptr in header getString");
            std::string label = "";
            if(!ctx.node().right().children().empty()) {
                string gotstr = ctx.node().right().getString(0);
                CHECK_ERROR("Invalid first string in header getString");
                label = gotstr.to_std();
            }
            std::string ribbon_label = "";
            if(ctx.node().right().children().length()==2) {
                string gotstr = ctx.node().right().getString(1);
                CHECK_ERROR("Invalid second string in header getString");
                ribbon_label = gotstr.to_std();
            }
            Header header(ptr); 
            string data = header.getString(label,ribbon_label);
            CHECK_ERROR("Key not found ",label," in header getString");
            string output = resolve_string_ticket(ctx.node());
            output = data.to_std();
        });
        uint32_t header_putString_id = overload_type(header_id,list<std::string>{".'putString'",".'putString'(string)",".'putString'(string, string)",".'putString'(string, string, string)"},"HEADER_PUTSTRING",deadptr,[this](Context& ctx){
            standard_sub_process(ctx);
            Ptr ptr = ctx.node().getPtr(0);
            CHECK_ERROR("Invalid ptr in header putString");
            std::string label = "";
            if(!ctx.node().right().children().empty()) {
                string gotstr = ctx.node().right().getString(0);
                CHECK_ERROR("Invalid first string in header putString");
                label = gotstr.to_std();
            }
            std::string valstr = "";
            if(ctx.node().right().children().length()>1) {
                string gotstr = ctx.node().right().getString(1);
                CHECK_ERROR("Invalid second string in header putString");
                valstr = gotstr.to_std();
            }
            std::string ribbon_label = "";
            if(ctx.node().right().children().length()==3) {
                string gotstr = ctx.node().right().getString(2);
                CHECK_ERROR("Invalid third string in header putString");
                ribbon_label = gotstr.to_std();
            }
            Header header(ptr); 
            header.putString(label,valstr,ribbon_label);
        });

        // uint32_t check_messages_id = add_function("check_messages",[this](Context& ctx){
        //     if(ctx.node().children().empty()) {
        //         throw_error("script:check_messages no header argument was provided");
        //         return;
        //     }
        //     standard_sub_process(ctx);
        //     bool b = false;
        //     ColColCol msgpools = check_messages();
        //     if(msgpools.empty()) {
        //         ctx.node().value().set((void*)&b);
        //     } else {
        //         adopt_ptrs(msgpools,&types);
        //         uint32_t at = types.length();
        //         push_pools(types,msgpools);
        //         Header header = makePtr(types,at);
        //         print("Returning a found header: ",Ptr_as_string(header));
        //         ctx.node().getPtr(0) = header;
        //         b = true;
        //         ctx.node().value().set((void*)&b);
        //     }
        // },1,bool_id);
        uint32_t discard_message = add_function("discard_message",[this](Context& ctx){
            if(ctx.node().children().empty()) {
                throw_error("script:discard_message no header argument was provided");
                return;
            }
            standard_sub_process(ctx);
            Ptr p = ctx.node().getPtr(0);
            types.removeAt(p.pool);
        });


        // uint32_t save_pool_id = add_function("save_pool",[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     ColCol& col = resolve_to_pool(ctx.node().getPtr(0));
        //     string path = ctx.node().getString(1);
        //     auto out = openWriteStream(path.to_std());
        //     snapshot_col(out,col);
        // });

        // ColCol func_load_pool(Context& ctx) {
        //     standard_sub_process(ctx);
        //     string path = ctx.node().getString(0);
        //     auto in = openReadStream(path.to_std());
        //     return load_snapshot_colcol(in);
        // }
        // uint32_t load_pool_id = add_function("load_pool",[this](Context& ctx){
        //     Ptr p(uid,(uint32_t)types.length(),0,0);
        //     ColCol col = func_load_pool(ctx);
        //     types.push(col);
        //     ctx.node().value().set((void*)&p);
        // },sizeof(Ptr),colcol_id);
        // uint32_t load_pool_at_id = add_function("load_pool_at",[this](Context& ctx){
        //     ColCol col = func_load_pool(ctx);
        //     uint32_t at = ctx.node().getInt(1);
        //     Ptr p(uid,at,0,0);
        //     insert_pools(types,{&col},at);
        //     ctx.node().value().set((void*)&p);
        // },sizeof(Ptr),colcol_id);


        // uint32_t check_equality_int = overload_type(int_id,"==int","CHECK_EQUALITY_INT",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     bool result = (*(int*)ctx.node().children()[0].value().get()==*(int*)ctx.node().children()[1].value().get());
        //     ctx.node().value().set((void*)&result);
        // });
        // uint32_t check_noequality_int = overload_type(int_id,"!=int","CHECK_NOEQUALITY_INT",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     bool result = (*(int*)ctx.node().children()[0].value().get()!=*(int*)ctx.node().children()[1].value().get());
        //     ctx.node().value().set((void*)&result);
        // });

        uint32_t check_equality_node = overload_type(node_id,"==node","CHECK_EQUALITY_NODE",make_global_value(bool_id),[this](Context& ctx){
            standard_sub_process(ctx);
            bool result = (ctx.node().getNode(0)==ctx.node().getNode(1));
            ctx.node().value().set((void*)&result);
        });
        uint32_t check_noequality_node = overload_type(node_id,"!=node","CHECK_NOEQUALITY_NODE",make_global_value(bool_id),[this](Context& ctx){
            standard_sub_process(ctx);
            bool result = (ctx.node().getNode(0)!=ctx.node().getNode(1));
            ctx.node().value().set((void*)&result);
        });

        // uint32_t check_equality_ptr = overload_type(ptr_id,"==ptr","CHECK_EQUALITY_PTR",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     bool result = (ctx.node().getPtr(0)==ctx.node().getPtr(1));
        //     ctx.node().value().set((void*)&result);
        // });
        // uint32_t check_noequality_ptr = overload_type(ptr_id,"!=ptr","CHECK_NOEQUALITY_PTR",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     bool result = (ctx.node().getPtr(0)!=ctx.node().getPtr(1));
        //     ctx.node().value().set((void*)&result);
        // });

        // uint32_t check_equality_string = overload_type(string_id,"==string","CHECK_EQUALITY_STRING",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     string l(*(Ptr*)ctx.node().children()[0].value().get());
        //     string r(*(Ptr*)ctx.node().children()[1].value().get());
        //     bool result = false;
        //     if(l.length()!=r.length()) {ctx.node().value().set((void*)&result); return;}
        //     for(int i=0;i<l.length();i++) {
        //         if(l.at(i)!=r.at(i)) {
        //             ctx.node().value().set((void*)&result);
        //             return;
        //         }
        //     }
        //     result = true;
        //     ctx.node().value().set((void*)&result);
        // });
        // uint32_t check_noequality_string = overload_type(string_id,"!=string","CHECK_NOEQUALITY_STRING",make_global_value(bool_id),[this](Context& ctx){
        //     x_handlers.run(check_equality_string)(ctx);
        //     bool b = !(*(bool*)ctx.node().value().get());
        //     ctx.node().value().set((void*)&b);
        // });

        // uint32_t check_lessthan_or_equalsto_int = overload_type(int_id,"<=int","CHECK_LEQ_INT",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     bool result = (*(int*)ctx.node().children()[0].value().get()<=*(int*)ctx.node().children()[1].value().get());
        //     ctx.node().value().set((void*)&result);
        // });
        // uint32_t check_greaterthan_or_equalsto_int = overload_type(int_id,">=int","CHECK_GEQ_INT",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     bool result = (*(int*)ctx.node().children()[0].value().get()>=*(int*)ctx.node().children()[1].value().get());
        //     ctx.node().value().set((void*)&result);
        // });
        // uint32_t check_lessthan_int = overload_type(int_id,"<int","CHECK_LT_INT",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     DEBUG_ONLY(if(ERROR_FLAG) {return;});
        //     bool result = (*(int*)ctx.node().children()[0].value().get()<*(int*)ctx.node().children()[1].value().get());
        //     ctx.node().value().set((void*)&result);
        // });
        // uint32_t check_greaterthan_int = overload_type(int_id,">int","CHECK_GT_INT",make_global_value(bool_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     DEBUG_ONLY(if(ERROR_FLAG) {return;});
        //     bool result = (*(int*)ctx.node().children()[0].value().get() > *(int*)ctx.node().children()[1].value().get());
        //     ctx.node().value().set((void*)&result);
        // });

        // uint32_t increment_int = overload_type(int_id,"++","INCREMENT_INT",make_global_value(int_id),[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     ctx.node().value(ctx.node().children()[0].value());
        //     int inced = *(int*)ctx.node().value().get()+1;
        //     if(ctx.node().value().data_col().heterogenous) {
        //         ctx.node().value().data_col().qset(ctx.node().value().data_ptr().sidx,(void*)&inced,ctx.node().value().size());
        //     } else {
        //         ctx.node().value().set((void*)&inced);
        //     }
        // });


        uint32_t valueGet_id = overload_type(value_id,".'get'","VALUE_GET",deadptr,[this](Context& ctx){
            standard_sub_process(ctx);
            Value v = (Value&)*(Ptr*)ctx.node().children()[0].value().get();
            ctx.node().value(v);
        });
        uint32_t valueGetStr_id = overload_type(value_id,".'getStr'","VALUE_GETSTR",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
            standard_sub_process(ctx);
            Value v = (Value&)*(Ptr*)ctx.node().children()[0].value().get();
            ctx.node().value(v);
            resolve_string_ticket(ctx.node());
        });
        uint32_t valueGetNode_id = overload_type(value_id,".'getNode'","VALUE_GETNODE",make_global_value(node_id,sizeof(Ptr)),[this](Context& ctx){
            standard_sub_process(ctx);
            Node v = (Value&)*(Ptr*)ctx.node().children()[0].value().get();
            ctx.node().value(v);
        });
        uint32_t valueGetInt_id = overload_type(value_id,".'getInt'","VALUE_GETINT",make_global_value(int_id),[this](Context& ctx){
            standard_sub_process(ctx);
            Value v = (Value&)*(Ptr*)ctx.node().children()[0].value().get();
            ctx.node().value(v);
        });
        uint32_t value_set_id = overload_type(value_id,".'set'(any)","VALUE_SET",deadptr,[this](Context& ctx){
            standard_sub_process(ctx);
            Value v = (Value&)*(Ptr*)ctx.node().children()[0].value().get();
            void* d = ctx.node().children()[1].children()[0].value().get();
            v.set(d);
        });
        uint32_t value_retype_id = overload_type(value_id,".'retype'(any)","VALUE_RETYPE",deadptr,[this](Context& ctx){
            standard_sub_process(ctx);
            uint32_t tag = ctx.node().right().getInt(0);
            Value v = ctx.node().getValue(0);
            v.retype(tag,size_of(tag));
        });
        uint32_t give_value_id = add_function("give_value",[this](Context& ctx){
            standard_sub_process(ctx);
            ctx.node().getNode(0).value(ctx.node().getValue(1));
        });

        uint32_t node_asid_id = overload_type(node_id,".'asID'","NODE_ASID",make_global_value(int_id),[this](Context& ctx){
            standard_sub_process(ctx);
            uint32_t id = (*(Ptr*)ctx.node().children()[0].value().get()).idx;
            ctx.node().value().set((void*)&id);
        });
        uint32_t node_astid_id = overload_type(node_id,".'asTID'","NODE_ASTID",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
            standard_sub_process(ctx);
            string output = resolve_string_ticket(ctx.node());
            Node n = ctx.node().getNode(0);
            CHECK_ERROR("Bad Node in node_asTID");
            output = n.name().to_std()+"_"+std::to_string(n.idx);
        });
        uint32_t node_has_qual_id = overload_type(node_id,".'has_qual'(int)","NODE_HAS_QUAL",make_global_value(bool_id),[this](Context& ctx){
            standard_sub_process(ctx);
            Node n = ctx.node().getNode(0);
            CHECK_ERROR("Bad Node in node_has_qual");
            uint32_t qualtype = ctx.node().right().getInt(0);
            CHECK_ERROR("Bad int in node_has_qual");
            bool b = n.has_qual(qualtype);
            ctx.node().value().set((void*)&b);
        });


        uint32_t std_sub_proccess_id = add_function("subprocess",[this](Context& ctx){
            standard_sub_process(ctx);
            Context c = (Context&)*(Ptr*)ctx.node().children()[0].value().get();
            standard_sub_process(c);
        });

        //Investigate why this isn't working later
        // uint32_t context_doat = overload_type(context_id,".\"p\"","DOAT",deadptr,[this](Context& ctx){
        //     standard_sub_process(ctx);
        //     Context context = (Context&)*(Ptr*)ctx.node().children()[0].value().get();
        //     print("Source ptr of ",Ptr_as_string(context),": ",Ptr_as_string(context.source_ptr()));
        // });


        // uint32_t string_equals_id = overload_type(string_id,"=string","STRING_EQUALS",deadptr,[this](Context& ctx){
        //     uint32_t old_type = ctx.node().type();
        //     standard_sub_process(ctx);
        //     if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
        //     ctx.node().getString(0) = ctx.node().getString(1).to_std();
        // });
        // uint32_t string_append_id = overload_type(string_id,"+string","STRING_APPEND",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
        //     uint32_t old_type = ctx.node().type();
        //     //sub_process_node(ctx,ctx.node().left()); <- do proper subprocessing so that dynamic overloads work with + in this context, not worth it right now because... well you generally know what you're adding!
        //     process_node(ctx,ctx.node().left());
        //     if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
        //     std::string l = ctx.node().getString(0).to_std();
        //     process_node(ctx,ctx.node().right());
        //     if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
        //     std::string r = ctx.node().getString(1).to_std();
        //     string output = resolve_string_ticket(ctx.node());
        //     output = l+r;
        // });
        // uint32_t string_append_eq_id = overload_type(string_id,"+=string","STRING_APPEND_EQ",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
        //     process_node(ctx,ctx.node().right());
        //     std::string r = ctx.node().getString(1).to_std();
        //     process_node(ctx,ctx.node().left());
        //     string l = ctx.node().getString(0);
        //     l.push(r);
        //     ctx.node().value(ctx.node().left().value());
        // });

        uint32_t string_func_append_id = overload_type(string_id,".'append'(string)","STRING_FUNC_APPEND",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
            standard_sub_process(ctx);
            Node left = ctx.node().children()[0]; Node right = ctx.node().children()[1];
            DEBUG_ONLY(if(ERROR_FLAG) return;)
            Node right_child = ctx.node().children()[1].children()[0];
            DEBUG_ONLY(if(ERROR_FLAG) return;)
            void* lv = left.value().get(); void* rv = right_child.value().get();
            DEBUG_ONLY(if(ERROR_FLAG) return;)
            string l(*(Ptr*)lv);
            string r(*(Ptr*)rv);
            l.push(r.to_std());
            ctx.node().value(ctx.node().children()[0].value());
        });        

        uint32_t split_str_id = add_function("split_str",[this](Context& ctx){
            standard_sub_process(ctx);
            string str = ctx.node().getString(0);
            string delimiter = ctx.node().getString(1);
            CHECK_ERROR("Bad string in split_str");
            Ptr p = resolve_ticket(ctx.node(),sizeof(Ptr),string_id);
            Col& data = resolve_to_col(p);
            list<std::string> split = split_str(str.to_std(), delimiter.at(0));
            while(data.length() > split.length()) {
                recycle_column(*(Ptr*)data.last());
                data.removeAt(data.length()-1);
            }
            for(int i=0;i<split.length();i++) {
                if(i<resolve_to_col(p).length()) {
                    string s = (string&)*(Ptr*)resolve_to_col(p)[i];
                    s = split[i];
                } else {
                    string s = get_ticket(p,getOrPutPool(resolve_to_subunit(p),"Names"),char_id);
                    s = split[i];
                    resolve_to_col(p).push((void*)&s);
                }
            }
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);


        uint32_t colsize_id = add_function("_colsize",[this](Context& ctx){
            Node left = ctx.node().children()[0];
            
        },4,int_id);

        uint32_t ptr_size_id = add_function("ptr_size",[this](Context& ctx){
            uint32_t s = sizeof(Ptr);
            ctx.node().value().set((void*)&s);
        },4,int_id);

        uint32_t make_value_id = add_function("make_value",[this](Context& ctx){
            Value v = make_value(ctx.node().value());
            if(ctx.node().children().length()==2) {
                standard_sub_process(ctx);
                int type = *(int*)ctx.node().children()[0].value().get();
                int size = *(int*)ctx.node().children()[1].value().get();
                v.type(type); v.size(size);
                v.init_data();
            }
            ctx.node().value().set((void*)&v);
        },sizeof(Ptr),value_id);

        uint32_t recycle_id = add_function("recycle",[this](Context& ctx){
            standard_sub_process(ctx);
            recycle(ctx.node().getPtr());
        });

        uint32_t cleanup_id = add_function("cleanup",[this](Context& ctx){
            standard_sub_process(ctx);
            cleanup_node(ctx.node().getNode(0));
        });

        uint32_t stoi_id = add_function("stoi",[this](Context& ctx){
            standard_sub_process(ctx);
            string s = (string&)*(Ptr*)ctx.node().children()[0].value().get();
            int stoid = std::stoi(s.to_std());
            ctx.node().value().set((void*)&stoid);
        },4,int_id);
        uint32_t stof_id = add_function("stof",[this](Context& ctx){
            standard_sub_process(ctx);
            string s = ctx.node().getString(0);
            float stof = std::stof(s.to_std());
            ctx.node().value().set((void*)&stof);
        },sizeof(float),float_id);

        uint32_t string_to_Ptr_id = add_function("string_to_Ptr",[this](Context& ctx){
            standard_sub_process(ctx);
            string s = (string&)*(Ptr*)ctx.node().children()[0].value().get();
            Ptr p = string_to_Ptr(s.to_std());
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);


        uint32_t make_unit_id = add_function("make_unit",[this](Context& ctx){
            standard_sub_process(ctx);
            Unit* unit = new Unit();
            uint32_t unitid = unit->uid;
            ctx.node().value().set((void*)&unitid);
        },4,int_id);

        uint32_t randi_id = add_function("randi",[this](Context& ctx){
            standard_sub_process(ctx);
            int min = *(int*)ctx.node().children()[0].value().get();
            int max = *(int*)ctx.node().children()[1].value().get();
            int rand = randi(min,max);
            ctx.node().value().set((void*)&rand);
        },4,int_id);

        uint32_t unit_error_id = add_function("unit_error",[this](Context& ctx){
            ctx.node().set((void*)&UERROR_FLAG);
        },1,bool_id);
        uint32_t unit_errors_id = add_function("unit_errors",[this](Context& ctx){
            Ptr p = resolve_ticket(ctx.node(),sizeof(Ptr),string_id);
            Col& data = resolve_to_col(p);
            while(data.length() > UERRORS.length()) {
                recycle_column(*(Ptr*)data.last());
                data.removeAt(data.length()-1);
            }
            for(int i=0;i<UERRORS.length();i++) {
                if(i<data.length()) {
                    string s = (string&)*(Ptr*)data[i];
                    s = UERRORS[i];
                } else {
                    string s = get_ticket(name_store_id,1,char_id);
                    s = UERRORS[i];
                    data.push((void*)&s);
                }
            }
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t error_fatality_id = add_function("error_fatality",[this](Context& ctx){
            standard_sub_process(ctx);
            if(ctx.node().children().length()>0) {
                ERROR_FATAL.store(is_val_truthy(ctx.node().c0().value()));
            }
            bool fatal = ERROR_FATAL.load(std::memory_order_relaxed);
            ctx.node().value().set((void*)&fatal);
        },1,bool_id,"bool error_fatality(optional bool enable_or_disable)\n   returns the current error fatality state or sets it if provided with a bool");


        uint32_t gather_pools_id = add_function("gather_pools",[this](Context& ctx){

        },sizeof(Ptr),ptr_id);

        uint32_t color_of_string_id = add_function("color_of_string",[this](Context& ctx){
            standard_sub_process(ctx);
            string got = ctx.node().getString(0);
            CHECK_ERROR("Invalid first arg in color_of_string");
            std::string color = color_of_string(got.to_std());
            string output = resolve_string_ticket(ctx.node());
            output = color;
        },sizeof(Ptr),string_id);

        uint32_t list_files_in_directory_id = add_function("list_files_in_directory",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string path = ((string&)(*(Ptr*)ctx.node().children()[0].value().get())).to_std();
            Ptr p = resolve_ticket(ctx.node(),sizeof(Ptr),string_id);
            Col& data = resolve_to_col(p);
            list<std::string> files = listFilesInDirectory(path);
            while(data.length() > files.length()) {
                recycle_column(*(Ptr*)data.last());
                data.removeAt(data.length()-1);
            }
            for(int i=0;i<files.length();i++) {
                if(i<data.length()) {
                    string s = (string&)*(Ptr*)data[i];
                    s = files[i];
                } else {
                    string s = get_ticket(name_store_id,1,char_id);
                    s = files[i];
                    data.push((void*)&s);
                }
            }
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        
        uint32_t list_directories_in_directory_id = add_function("list_directories_in_directory",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string path = ((string&)(*(Ptr*)ctx.node().children()[0].value().get())).to_std();
            Ptr p = resolve_ticket(ctx.node(),sizeof(Ptr),string_id);
            Col& data = resolve_to_col(p);
            list<std::string> dirs = listDirectoriesInDirectory(path);
            while(data.length() > dirs.length()) {
                recycle_column(*(Ptr*)data.last());
                data.removeAt(data.length()-1);
            }
            for(int i=0;i<dirs.length();i++) {
                if(i<data.length()) {
                    string s = (string&)*(Ptr*)data[i];
                    s = dirs[i];
                } else {
                    string s = get_ticket(name_store_id,1,char_id);
                    s = dirs[i];
                    data.push((void*)&s);
                }
            }
            ctx.node().value().set((void*)&p);
        },sizeof(Ptr),ptr_id);
        uint32_t create_directory_id = add_function("create_directory",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string path = ((string&)(*(Ptr*)ctx.node().children()[0].value().get())).to_std();
            std::error_code ec;
            std::filesystem::create_directories(path, ec);
            if(ec) print(red("create_directory failed for "+path+": "+ec.message()));
        });
        uint32_t remove_file_id = add_function("remove_file",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string path = ((string&)(*(Ptr*)ctx.node().children()[0].value().get())).to_std();
            std::error_code ec;
            std::filesystem::remove(path, ec);
            if(ec) print(red("remove_file failed for "+path+": "+ec.message()));
        });
        uint32_t remove_directory_id = add_function("remove_directory",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string path = ((string&)(*(Ptr*)ctx.node().children()[0].value().get())).to_std();
            std::error_code ec;
            std::filesystem::remove_all(path, ec);
            if(ec) print(red("remove_directory failed for "+path+": "+ec.message()));
        });
        uint32_t rename_file_id = add_function("rename_file",[this](Context& ctx){
            standard_sub_process(ctx);
            std::string path = ((string&)(*(Ptr*)ctx.node().children()[0].value().get())).to_std();
            std::string new_name = ((string&)(*(Ptr*)ctx.node().children()[1].value().get())).to_std();
            std::error_code ec;
            std::filesystem::rename(path, new_name, ec);
            if(ec) print(red("rename failed for "+path+": "+ec.message()));
        });


        bool build_native_frame(value_col subvals,std::vector<void*>& frame) {
            frame.assign(subvals.length(), nullptr);
            for(uint32_t i = 0; i < subvals.length(); i++) {
                Value v = subvals.get(i);
                if(!is_live(v)) continue;
        
                Col& vcol = resolve_to_col(v);
        
                if(!vcol.live || v.gen != vcol.gen) {
                    throw_error("Native: stale Value at slot ", i);
                    return false;
                }
        
                Ptr p = v.data_ptr();
        
                if(!is_live(p)) continue;
        
                Col& col = resolve_to_col(p);
        
                if(!col.live || p.gen != col.gen) {
                    throw_error("Native: stale dataptr at slot ", i);
                    return false;
                }
        
                if(!col.storage) continue;
        
                if(col.heterogenous) {
                    if(p.sidx >= col.size) continue;
                } else {
                    if(p.sidx >= col.length()) continue;
                }
        
                frame[i] = resolve_ptr(p);
            }
        
            return true;
        }
        bool jit_run(const void* code, size_t size, int& result, void** frame = nullptr) {
            if(!code || size==0) {
                throw_error("jit: empty instruction buffer");
                return false;
            }
        
        #if defined(__APPLE__) && (defined(__aarch64__) || defined(__arm64__))
        
            void* buf = mmap(
                nullptr, size,
                PROT_READ | PROT_WRITE | PROT_EXEC,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_JIT,
                -1, 0
            );
        
        #else
        
            void* buf = mmap(
                nullptr, size,
                PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS,
                -1, 0
            );
        
        #endif
        
            if(buf==MAP_FAILED) {
                throw_error("jit: mmap failed: ",strerror(errno));
                return false;
            }
        
        #if defined(__APPLE__) && (defined(__aarch64__) || defined(__arm64__))
        
            pthread_jit_write_protect_np(0);
            memcpy(buf,code,size);
            pthread_jit_write_protect_np(1);
        
            sys_icache_invalidate(buf,size);
        
        #else
        
            memcpy(buf,code,size);
        
            __builtin___clear_cache(
                (char*)buf,
                (char*)buf + size
            );
        
            if(mprotect(buf,size,PROT_READ | PROT_EXEC)!=0) {
                int error = errno;
                munmap(buf,size);
                throw_error("jit: mprotect failed: ",strerror(error));
                return false;
            }
        
        #endif
            if(frame) {
                using JitFunc = int (*)(void**);
                JitFunc func = (JitFunc)buf;
                result = func(frame);
            } else {
                using JitFunc = int (*)();
                JitFunc func = (JitFunc)buf;
                result = func();
            }
            if(munmap(buf,size)!=0) {
                throw_error("jit: munmap failed: ",strerror(errno));
                return false;
            }
        
            return true;
        }
        uint32_t jitthis_id = add_function("jitthis",[this](Context& ctx) {
            standard_sub_process(ctx);
            CHECK_ERROR("jit: error processing arguments");
            Value v = ctx.node().c0().value();
            if(!is_live(v)||!is_ptr_alias(v.type())||!is_live(v.data_ptr())) {
                throw_error("jit: expected a column reference");
                return;
            }
            Ptr ptr = ctx.node().getPtr(0);
            if(!is_live(ptr)) {
                throw_error("jit: dead instruction column");
                return;
            }
            Col& col = resolve_to_col(ptr);
            CHECK_ERROR("jit: invalid instruction column");
            if(col.tag!=int_id||col.element_size!=4) {
                throw_error("jit: expected an integer column");
                return;
            }
            int result = 0;
            if(ctx.node().children().length()>1) {
                Value fv = ctx.node().c1().value();
                if(!is_live(fv)||!is_ptr_alias(fv.type())||!is_live(fv.data_ptr())) {
                    throw_error("jit: expected a frame column reference");
                    return;
                }
                Ptr fp = ctx.node().getPtr(1);
                if(!is_live(fp)) {
                    throw_error("jit: dead frame column");
                    return;
                }
                Col& fcol = resolve_to_col(fp);
                CHECK_ERROR("jit: invalid frame column");
                if(fcol.tag!=value_id||fcol.element_size!=sizeof(Ptr)) {
                    throw_error("jit: expected a Value column");
                    return;
                }
                std::vector<void*> frame;
                if(!build_native_frame((value_col&)fp,frame)) {
                    return;
                }
                CHECK_ERROR("jit: failed to build frame");
                if(!jit_run(col.storage,col.size,result,frame.data())) {
                    return;
                }
            } else {
                if(!jit_run(col.storage,col.size,result)) {
                    return;
                }
            }
            ctx.node().value().set((void*)&result);
        },4,int_id);
        uint32_t native_arch_id = add_function("native_arch",[this](Context& ctx) {
            string s = resolve_string_ticket(ctx.node());
            #if defined(__aarch64__) || defined(__arm64__)
                    s = "arm64";
            #elif defined(__x86_64__)
                    s = "x86_64";
            #elif defined(__riscv) && __riscv_xlen == 64
                    s = "riscv64";
            #else
                    s = "unknown";
            #endif
        },sizeof(Ptr),string_id);

        uint32_t native_id = make_tokenized_keyword("native");
        bool native_accepts_scope = register_accepts_scope_from_opp(native_id);
        

        std::string encode_capture(const std::string& s) {
            std::string out;
            for(char c : s) {
                if(c == '\'') out += "`Q`";
                else if(c == '@') out += "`A`";
                else if(c == '`') out += "`B`";
                else out += c;
            }
            return out;
        }
        std::string decode_capture(const std::string& s) {
            std::string out;
            for(int i=0; i<s.length(); i++) {
                if(s[i]=='`' && i+2<s.length() && s[i+2]=='`') {
                    if(s[i+1]=='Q') { out += '\''; i+=2; }
                    else if(s[i+1]=='A') { out += '@'; i+=2; }
                    else if(s[i+1]=='B') { out += '`'; i+=2; }
                    else out += s[i];
                } else out += s[i];
            }
            return out;
        }

        void e_stage_assignment_handler(Context& ctx) {
            Node left = ctx.node().children()[0];
            Node right = ctx.node().children()[1];
            if(!is_live(left.value())||!is_live(right.value())) {
                log(red("Unable to do e stage assignment handler because one of the values is missing"));
                return;
            }
            ctx.node().quals().push((make_node(ctx.node(),live_qual))); //This liveness thing is kludgy but I'm tired and just trying to get ctx.source = "wub" to work
            process_node(ctx,left);
            if(left.has_qual(live_qual)) { //Transfer liveness
                if(!right.has_qual(live_qual)) {
                    right.value().quals().push(make_node(ctx.node(),live_qual));
                }
            } else {
                ctx.node().quals().pop(); //Kill it
            }

            int const_at = left.value().find_qual(constant_qual);
            if(const_at==-1) { //A value is constant if it's only asigned once
                if(!left.has_qual(assigned_qual)) {
                    left.value().quals().push(make_node(ctx.node(),constant_qual));
                }
            } else {
                left.value().quals().removeAt(const_at);
            }

            if(!left.has_qual(assigned_qual)) {
                left.value().quals().push(make_node(ctx.node(),assigned_qual));
            }
        };
        void e_stage_binary_handler(Context& ctx) {
            Node left = ctx.node().children()[0];
            Node right = ctx.node().children()[1];
            if(!is_live(left.value())||!is_live(right.value())) {
                log(red("Unable to do e stage binary handler because one of the values is missing"));
                return;
            }
            if(ctx.node().has_qual(live_qual)) {
                if(!right.has_qual(live_qual)) {
                    right.value().quals().push(make_node(ctx.node(),live_qual));
                }
                if(!left.has_qual(live_qual)) {
                    left.value().quals().push(make_node(ctx.node(),live_qual));
                }
            } else {
                if(left.has_qual(live_qual)) { //Transfer liveness
                    ctx.node().quals().push((make_node(ctx.node(),live_qual)));
                    if(!right.has_qual(live_qual)) {
                        right.value().quals().push(make_node(ctx.node(),live_qual));
                    }
                } else if(right.has_qual(live_qual)) {
                    ctx.node().quals().push((make_node(ctx.node(),live_qual)));
                    left.value().quals().push(make_node(ctx.node(),live_qual));
                }
            }
        };
        void e_scoped_handler(Context& ctx) {
            if(!ctx.node().scopes().empty()) {
                Node scope = ctx.node().scopes()[0];
                for(int i=0;i<scope.children().length();i++) {
                    if(scope.children()[i].has_qual(live_qual)) {
                        ctx.node().quals().push(make_node(ctx.node(),live_qual));
                        break;
                    }
                }
            }
            if(ctx.node().has_qual(live_qual)) {
                for(int i=0;i<ctx.node().children().length();i++) {
                    Node c = ctx.node().children().get(i);
                    if(is_live(c.value())&&!c.has_qual(live_qual)) {
                        c.value().quals().push(make_node(ctx.node(),live_qual));
                    } else if(!is_live(c.value())) {
                        c.quals().push(make_node(ctx.node(),live_qual));
                    }
                }
            }
            standard_sub_process(ctx);
        }

        void e_pass_prune_dead(node_col nodes) {
            for(int i=nodes.length()-1;i>=0;i--) {
                Node node = nodes[i];
                log("Pruning: ",node_info(node));
                e_pass_prune_dead(node.children());
                for(int s = 0;s<node.scopes().length();s++) {
                    if(node.scopes()[s].owner()==node)
                        e_pass_prune_dead(node.scopes()[s].children());
                }
                if(!node.has_qual(live_qual)) {
                    log(yellow("Recycled: "+Ptr_as_string(nodes.get(i))));
                    recycle_node(nodes.get(i));
                    nodes.removeAt(i);
                }
            }
        };

        uint32_t bumpid = add_function("BUMP",[](Context& ctx){});

        

        uint32_t precompile_brace = add_token_combo("precompile_brace",'#','#');
        uint32_t comment_brace = add_token_combo("comment_brace",'/','/');

        void init() override {
            register_type("list",ptr_id,sizeof(Ptr));
            x_handlers[init_property_id] = [this](Context& ctx){standard_sub_process(ctx);};

            // overload_type(string_id,list<std::string>{".'substr'(any)", ".'substr'(any,any)"},"STRING_SUBSTR",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
            //     standard_sub_process(ctx);
            //     string output = resolve_string_ticket(ctx.node());
            //     string str = ctx.node().getString(0);
            //     CHECK_ERROR("Bad args in string_substr");
            //     int from = ctx.node().right().getInt(0);
            //     int to = str.length()-from;
            //     if(ctx.node().right().children().length()>1) {
            //         to = ctx.node().right().getInt(1);
            //     }
            //     output.col().clear();
            //     for(int i=from;i<from+to;i++) {
            //         output.push(str.at(i));
            //     }
            // });
            // overload_type(string_id,list<std::string>{".'slice'(any,any)", ".'slice'(any,any,any)", ".'slice'(any,any,any,any)"},"STRING_SLICE",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
            //     standard_sub_process(ctx);
            //     Node left = ctx.node().children()[0];
            //     Node right = ctx.node().children()[1];
            //     CHECK_ERROR("Bad args in string_slice");
            //     if(!is_live(ctx.node().value().data_ptr())||!is_live(*(Ptr*)ctx.node().value().get())) {
            //         Ptr ticket = get_ticket(data_store_id,1,char_id);
            //         ctx.node().value().set((void*)&ticket);
            //     }
            //     string target(*(Ptr*)ctx.node().value().get());
            //     Ptr ptr = *(Ptr*)left.value().get();
            //     int from = 0;
            //     int to = 0; //Add some deffensive checking here later
            //     if(right.children()[0].value().type()==string_id) {
            //         string refstr(*(Ptr*)right.children()[0].value().get());
            //         string fromstr(ptr);
            //         from = fromstr.find(refstr,0,*(int*)right.children()[1].value().get())+1;
            //         to = fromstr.find(refstr,0,*(int*)right.children()[2].value().get());
            //     } else {
            //         from = *(int*)right.children()[0].value().get();
            //         to = *(int*)right.children()[1].value().get();
            //     }
            //     target.col().clear();
            //     for(int i=from;i<to;i++) {
            //         target.push(*(char*)resolve_to_col(ptr)[i]);
            //     }
            // });
            // overload_type(string_id,list<std::string>{".'find'(any)", ".'find'(any,any)", ".'find'(any,any,any)"},"STRING_FIND",make_global_value(int_id,4),[this](Context& ctx){
            //     standard_sub_process(ctx);
            //     Node left = ctx.node().children()[0];
            //     Node right = ctx.node().children()[1];
            //     Ptr ptr = ctx.node().getPtr(0);
            //     CHECK_ERROR("Bad args in string_find");
            //     Col& tcol = resolve_to_col(ptr);
            //     string refstr(*(Ptr*)right.children()[0].value().get());
            //     int start_at = 0;
            //     if(right.children().length()>1) {
            //         start_at = *(int*)right.children()[1].value().get();
            //     }
            //     int nth_of = 1;
            //     if(right.children().length()>2) {
            //         nth_of = *(int*)right.children()[2].value().get();
            //     }
            //     int found_id = string(ptr).find(refstr,start_at,nth_of);
            //     ctx.node().value().set((void*)&found_id);
            // });

            overload_type(string_id,"|*^+int",reg_id("THRONGLIZE"),make_global_value(ptr_id,sizeof(Ptr),0,int_id,4));

            r_handlers[group_id] = [this](Context& ctx){
                if(is_live(ctx.node().value()) && ctx.node().value().type() != 0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) {
                    ctx.node().value(make_value(ctx.root(),collection_id,sizeof(Ptr)));
                    ctx.node().value().sub_type(duck_id);
                    ctx.node().value().sub_size(1);
                }
            };
            x_handlers[group_id] = [this](Context& ctx){
                for(uint32_t i=0;i<ctx.node().children().length();i++) {
                    if(ctx.node().children()[i].type()==property_id) {ctx.node().children()[i].type(init_property_id);}
                }
                
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}    

                Ptr to_ptr = resolve_ticket(ctx.node(),ctx.node().value().sub_size(),ctx.node().value().sub_type());
                if(ctx.node().children().length()==1&&ctx.node().c0().value().type()==ctx.node().c0().type()) {
                    //It's a type allocation literal
                } else {
                    YAPA_init(to_ptr,ctx.node(),false);
                    ctx.node().value().sub_type(resolve_to_col(to_ptr).tag);
                    ctx.node().value().sub_size(resolve_to_col(to_ptr).element_size);
                }
            };

            r_handlers[tscope_id] = [this](Context& ctx){
                if(is_live(ctx.node().value()) && ctx.node().value().type() != 0) return;
                standard_sub_process(ctx);
                resolve_overload(ctx);
                if(!is_live(ctx.node().value())) {
                    ctx.node().value(make_value(ctx.root(),tobject_id,sizeof(Ptr)));
                }
            };
            x_handlers[tscope_id] = [this](Context& ctx){
                for(uint32_t i=0;i<ctx.node().children().length();i++) {
                    if(ctx.node().children()[i].type()==property_id) {ctx.node().children()[i].type(init_property_id);}
                }
                uint32_t old_type = ctx.node().type();
                standard_sub_process(ctx);
                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}    

                Ptr to_ptr = resolve_ticket(ctx.node(),sizeof(Ptr),tobject_id); //<- not sure if this should be Ptr or not, may not matter, check with assignment
                YAPA_init(to_ptr,ctx.node(),true);
            };

            add_function("makePtr3",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr& p = *(Ptr*)ctx.node().value().get();
                uint32_t pool = *(int*)ctx.node().children()[0].value().get();
                uint32_t idx = *(int*)ctx.node().children()[1].value().get();
                uint32_t sidx = *(int*)ctx.node().children()[2].value().get();
                p.pool = pool; p.idx = idx; p.sidx = sidx;
                p.cachelevel = 3; p.cache = &types; p.specialization = 2;
            },sizeof(Ptr),ptr_id);

            // add_function("makeptr",[this](Context& ctx){
            //     standard_sub_process(ctx);
            //     Ptr p;
            //     uint32_t len = ctx.node().children().length();
            //     if(len==2) {
            //         p = Ptr(ctx.node().getInt(0),ctx.node().getInt(1));
            //     } else if(len==3) {
            //         p = Ptr(ctx.node().getInt(0),ctx.node().getInt(1),ctx.node().getInt(2));
            //     }
            //     // uint32_t pool = *(int*)ctx.node().children()[0].value().get();
            //     // uint32_t idx = *(int*)ctx.node().children()[1].value().get();
            //     // uint32_t sidx = *(int*)ctx.node().children()[2].value().get();
            //     // p.pool = pool; p.idx = idx; p.sidx = sidx;
            //     // p.cachelevel = 3; p.cache = &types; p.specialization = 2;
            // },sizeof(Ptr),ptr_id);


            //Temporary kludge methods until Ptrs become proper heterogenous systems
            add_function("getpool",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = *(Ptr*)ctx.node().children()[0].value().get();
                ctx.node().value().set((void*)&p.pool);
            },4,int_id);
            add_function("setpool",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr& p = *(Ptr*)ctx.node().children()[0].value().get();
                int val = *(int*)ctx.node().children()[1].value().get();
                p.pool = val;
            });
            add_function("getidx",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = *(Ptr*)ctx.node().children()[0].value().get();
                ctx.node().value().set((void*)&p.idx);
            },4,int_id);
            add_function("setidx",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr& p = *(Ptr*)ctx.node().children()[0].value().get();
                int val = *(int*)ctx.node().children()[1].value().get();
                p.idx = val;
            });
            add_function("getsidx",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = *(Ptr*)ctx.node().children()[0].value().get();
                ctx.node().value().set((void*)&p.sidx);
            },4,int_id);
            add_function("setsidx",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr& p = *(Ptr*)ctx.node().children()[0].value().get();
                int val = *(int*)ctx.node().children()[1].value().get();
                p.sidx = val;
            });

            uint32_t ptr_setsidx_id = add_binding_token_combo("PTR_SETSIDX_OP",13,12,'|','S','=');
            r_handlers[ptr_setsidx_id] = [this](Context& ctx){standard_sub_process(ctx);};
            overload_type(ptr_id, "|S=int", "PTR_SETSIDX", make_global_value(ptr_id, sizeof(Ptr)), [this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = ctx.node().getPtr(0);
                CHECK_ERROR("Invalid ptr in ptr_setsidx");
                int val = ctx.node().getInt(1);
                CHECK_ERROR("Invalid val in ptr_setsidx");
                p.sidx = val;
                ctx.node().value().set((void*)&p);
            });
            add_function("type_of",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t type = ctx.node().c0().value().type();
                ctx.node().value().set((void*)&type);
            },4,int_id);

            add_function("plen",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t pool = *(int*)ctx.node().children()[0].value().get();
                Ptr pptr(&types,pool,0,0);
                uint32_t plen = resolve_to_pool(pptr).length();
                ctx.node().value().set((void*)&plen);
            },4,int_id);

            add_function("clen",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t pool = *(int*)ctx.node().children()[0].value().get();
                uint32_t col = *(int*)ctx.node().children()[1].value().get();
                Ptr cptr(&types,pool,col,0);
                uint32_t clen = resolve_to_col(cptr).length();
                ctx.node().value().set((void*)&clen);
            },4,int_id);

            add_function("clabel",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t pool = 0;
                uint32_t col = 0;
                if(ctx.node().children()[0].value().type()==ptr_id) {
                    Ptr p = *(Ptr*)ctx.node().children()[0].value().get();
                    pool = p.pool; col = p.idx;
                } else {
                    pool = *(int*)ctx.node().children()[0].value().get();
                    col = *(int*)ctx.node().children()[1].value().get();
                }
                Ptr cptr(&types,pool,col,0);
                string output = resolve_string_ticket(ctx.node());
                output = resolve_to_col(cptr).label.to_std();
            },sizeof(Ptr),string_id);

            add_function("csetlabel",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t pool = 0;
                uint32_t col = 0;
                std::string label = "";
                if(ctx.node().children()[0].value().type()==ptr_id) {
                    Ptr p = *(Ptr*)ctx.node().children()[0].value().get();
                    pool = p.pool; col = p.idx;
                    label = ((string&)*(Ptr*)ctx.node().children()[1].value().get()).to_std();
                } else {
                    pool = *(int*)ctx.node().children()[0].value().get();
                    col = *(int*)ctx.node().children()[1].value().get();
                    label = ((string&)*(Ptr*)ctx.node().children()[2].value().get()).to_std();
                }
                Ptr cptr(&types,pool,col,0);
                resolve_to_col(cptr).label = label;
                resolve_to_pool(cptr).addcell(col,label.data(),label.size(),string_id);
            });

            add_function("resolve",[this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value().set(resolve_ptr(ctx.node().getPtr(0)));
            },0,duck_id);

            add_function("resolve_as_Ptr",[this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value().set(resolve_ptr(*(Ptr*)ctx.node().children()[0].value().get()));
            },sizeof(Ptr),ptr_id);

            add_function("resolve_as_Node",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr resolved = *(Ptr*)ctx.node().children()[0].value().get();
                ctx.node().value().set(resolve_ptr(resolved));
            },sizeof(Ptr),node_id);

            add_function("cast_to_Node",[this](Context& ctx){
                standard_sub_process(ctx);
                Node n = (Node&)*(Ptr*)ctx.node().children()[0].value().get();
                // if(n.cachelevel==3) n.cache = &types; //Figure out later why this isnt' working with string_to_Ptr
                ctx.node().value().set((void*)&n);
            },sizeof(Ptr),node_id);
            add_function("cast_to_Ptr",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = *(Ptr*)ctx.node().children()[0].value().get();
                // if(p.cachelevel==3) p.cache = &types; //Figure out later why this isnt' working with string_to_Ptr
                ctx.node().value().set((void*)&p);
            },sizeof(Ptr),ptr_id);
            add_function("cast_to_string",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = ctx.node().getPtr(0);
                ctx.node().value().set((void*)&p);
            },sizeof(Ptr),string_id);

            uint32_t cast_id = add_function("cast",[this](Context& ctx){
                Node target = ctx.node().c1();
                process_node(ctx,target);
                uint32_t type = labels_lookup[ctx.node().c0().name().to_std()];
                target.value().type(type);
            });
            t_handlers[cast_id] = [this](Context& ctx){
                Node target = ctx.node().c1();
                process_node(ctx,target);
                uint32_t type = labels_lookup[ctx.node().c0().name().to_std()];
                if(is_ptr_alias(type)) {
                    target.value().size(sizeof(Ptr));
                } else if(type==char_id||type==bool_id) {
                    target.value().size(1);
                } else {
                    target.value().size(4);
                }
                target.value().type(type);
                ctx.node().value(target.value());
            };
            r_handlers[cast_id] = [this](Context& ctx){
                resolve_overload(ctx);
            };

            add_function("paranoid_qual_kill",[this](Context& ctx){
                standard_sub_process(ctx);
                Context c = ctx.node().getContext(0);
                c.qual(deadptr);
            });


            add_function("value_as_string",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                output = value_as_string(*(Ptr*)ctx.node().children()[0].value().get());
            },sizeof(Ptr),string_id);

            add_function("is_live",[this](Context& ctx){
                standard_sub_process(ctx);
                bool b = false;
                Ptr p = ctx.node().getPtr(0);
                // print(Ptr_to_string(p,p.cachelevel),"[",(int)p.specialization,"]");
                b = is_live(p);
                // print(b?"Y":"N");
                ctx.node().value().set((void*)&b);
            },1,bool_id);

            add_function("call_owner_as_string",[this](Context& ctx){
                //We *don't* standard sub process because we don't want to emit to source
                Node n = ctx.node().children()[0];
                Ptr ownerptr = n.scopes()[0].owner();
                string output = resolve_string_ticket(ctx.node());
                output = Ptr_to_string(ownerptr,ownerptr.cachelevel);
            },sizeof(Ptr),string_id);

            add_function("call_owner",[this](Context& ctx){
                //We *don't* standard sub process because we don't want to emit to source
                Node n = ctx.node().children()[0];
                Node owner = n.scopes()[0].owner();
                ctx.node().value().set((void*)&owner);
            },sizeof(Ptr),node_id);

            add_function("cast_to",[this](Context& ctx){
                standard_sub_process(ctx);
                int type = ctx.node().getInt(0);
                ctx.node().value().size(ctx.node().c1().value().size());
                ctx.node().value().type(type);
                ctx.node().value().data_ptr(ctx.node().c1().value().data_ptr());
                if(resolve_overload(ctx.root())) {
                    mark_and_skip(ctx);
                }
            });

            a_handlers[make_tokenized_keyword("register")] = [this](Context& ctx){
                ctx.node().quals() << turn_into_token(ctx.result().take(ctx.index()+1));
                make_tokenized_keyword(ctx.node().quals().last().name().to_std());
            };
            a_handlers[make_tokenized_keyword("newstage")] = [this](Context& ctx){
                ctx.node().quals() << turn_into_token(ctx.result().take(ctx.index()+1));
                reg_stage(ctx.node().quals().last().name().to_std()).default_function = [](Context& ctx){};
            };

            add_function("parenthise_node",[this](Context& ctx){
                standard_sub_process(ctx);
                resolve_string_ticket(ctx.node()) = parenthise_node(ctx.node().getNode(0));
            },sizeof(Ptr),string_id);

            add_function("set_binding_powers",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t type = ctx.node().getInt(0);
                int lbp = ctx.node().getInt(1);
                int rbp = ctx.node().getInt(2);
                set_binding_powers(type,lbp,rbp);
                //print("Set the binding powers for ",labels[type]," to ",lbp," ",rbp);
            });
            add_function("set_type_intentional_unary",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t type = ctx.node().getInt(0);
                intentional_unary[type] = ctx.node().getBool(1);
            });
            add_function("is_type_unary",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t type = ctx.node().getInt(0);
                bool b = is_unary_id(type);
                ctx.node().value().set((void*)&b);
            },1,bool_id);
            add_function("is_type_discard",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t type = ctx.node().getInt(0);
                bool b = discard_types.has(type);
                ctx.node().value().set((void*)&b);
            },1,bool_id);


            //Revist this idea later once we have proper closures
            add_function("add_function",[this](Context& ctx){
                standard_sub_process(ctx);
                string label = resolve_string_ticket(ctx.node().children()[0]);
                Node n = (Node&)*(Ptr*)ctx.node().children()[1].value().get();
                add_function(label.to_std(),[this,n](Context& ctx) mutable {
                    // g_ptr<Stage> old_stage = active_stage;

                    // start_stage(x_handlers);
                    // standard_travel_pass(this_node.scopes()[0],ctx);
                    // start_stage(old_stage);
                    
                });
            });

            add_function("capture_ptr",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                Ptr p = ctx.node().getPtr(0);
                output = capture_ptr(p);
            },sizeof(Ptr),string_id);
            add_function("retrive_ptr",[this](Context& ctx){
                standard_sub_process(ctx);
                string s = ctx.node().getString(0);
                Ptr p = string_to_Ptr(s.to_std());
                ctx.node().value().set((void*)&p);
            },sizeof(Ptr),ptr_id);
            also_called("retrieve_ptr","retrive_ptr");

            add_function("capture_node",[this](Context& ctx){
                string output = resolve_string_ticket(ctx.node());
                Node n = deadptr;
                if(ctx.node().c0().type()==func_call_id) {
                    n = ctx.node().c0().scope().owner();
                } else {
                    standard_sub_process(ctx);
                    n = ctx.node().getNode(0);
                }
                output = n.name().to_std()+"_"+std::to_string(n.idx);
            },sizeof(Ptr),string_id);

            add_function("capture_capture",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                string str = ctx.node().getString(0);
                CHECK_ERROR("Bad string in capture_capture");
                output = encode_capture(str.to_std());
            },sizeof(Ptr),string_id);
            add_function("retrive_capture",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                string str = ctx.node().getString(0);
                CHECK_ERROR("Bad string in retrive_capture");
                output = decode_capture(str.to_std());
            },sizeof(Ptr),string_id);
            also_called("retrieve_capture","retrive_capture");

            add_function("C0",[this](Context& ctx){
                Node c0 = ctx.sub().node().children()[0];
                ctx.node().value().set((void*)&c0);
            },sizeof(Ptr),node_id);
            add_function("C1",[this](Context& ctx){
                Node c1 = ctx.sub().node().children()[1];
                ctx.node().value().set((void*)&c1);
            },sizeof(Ptr),node_id);
    
            overload_type(node_id,".'c0'","NODE_c0",make_global_value(node_id,sizeof(Ptr)),[this](Context& ctx){
                standard_sub_process(ctx);
                Node n = (Node&)*(Ptr*)ctx.node().children()[0].value().get();
                Node c0 = n.children()[0];
                ctx.node().value().set((void*)&c0);
            });
            overload_type(node_id,".'c1'","NODE_c1",make_global_value(node_id,sizeof(Ptr)),[this](Context& ctx){
                standard_sub_process(ctx);
                Node n = (Node&)*(Ptr*)ctx.node().children()[0].value().get();
                Node c1 = n.children()[1];
                ctx.node().value().set((void*)&c1);
            });

            r_handlers[qmark_id] = [this](Context& ctx){
                standard_sub_process(ctx); //Because the second child is a : so  we just grab it's left value, so that other things know how to resolve against the qmark
                Value lv;
                if(ctx.node().children().length()==3) { //Case where the children are flat
                    lv = ctx.node().children()[1].value();
                } else if(ctx.node().children().length()==2) { //Case where we're using a : or other grouper
                    lv = ctx.node().children()[1].children()[0].value();
                }
                ctx.node().value(lv); //Just the same for now, in the future we can be a bit fancier
                resolve_overload(ctx);
            };
            x_handlers[qmark_id] = [this](Context& ctx){
                uint32_t old_type = ctx.node().type();
                process_child(ctx,0);
                CHECK_ERROR("Error processing ternary condition");
                if(ctx.node().type()!=old_type) {
                    standard_process(ctx);
                    return;
                }
                bool condition = is_val_truthy(ctx.node().c0().value());
                Node branch;
                if(ctx.node().children().length()==3) {
                    branch = ctx.node().children()[condition ? 1 : 2];
                } else if(ctx.node().children().length()==2) {
                    branch = ctx.node().children()[1].children()[condition ? 0 : 1];
                } else {
                    throw_error("Invalid ternary structure");
                    return;
                }
                process_node(ctx,branch);
                CHECK_ERROR("Error processing ternary branch");
                if(ctx.node().type()!=old_type) {
                    standard_process(ctx);
                    return;
                }
                ctx.node().value(branch.value());
            };



            add_function("dump_unit",[this](Context& ctx){
                standard_sub_process(ctx);
                bool clear = ctx.node().getBool(0);
                dump_unit(clear);
            });
            add_function("dump_subunit",[this](Context& ctx){
                standard_sub_process(ctx);
                bool clear = ctx.node().getBool(1);
                dump_subunit(resolve_to_subunit(ctx.node().getPtr(0)),clear);
            });
            add_function("dump_pool",[this](Context& ctx){
                standard_sub_process(ctx);
                ColCol* pool = nullptr;
                int poolid = 0;
                if(ctx.node().left().value().type()==int_id) {
                    poolid = ctx.node().getInt(0);
                    CHECK_ERROR("Unable to get poolid from left");
                    pool = &types[poolid];
                } else if(ctx.node().left().value().type()==colcol_id) {
                    Ptr p = ctx.node().getPtr(0);
                    CHECK_ERROR("Unable to get pool from left");
                    pool = &resolve_to_pool(p);
                }
                bool clear = ctx.node().getBool(1);
                CHECK_ERROR("Expected a bool as second arg in dump_pool");
                dump_pool(*pool,poolid,clear);
            });
            add_function("dump_pool_range",[this](Context& ctx){
                standard_sub_process(ctx);
                int from = ctx.node().getInt(0);
                int to = ctx.node().getInt(1);
                bool clear = ctx.node().getBool(2);
                for(int i=from;i<to;i++) {
                    dump_pool(types[i],i,(i==0?clear:false));
                }
            });
            add_function("print_col",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr ptr = ctx.node().getPtr(0);
                print_column(resolve_to_col(ptr));
            });
            add_function("col_to_string",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr ptr = ctx.node().getPtr(0);
                string output = resolve_string_ticket(ctx.node());
                output = column_to_string(resolve_to_col(ptr));
            },sizeof(Ptr),string_id);



           



            
            add_function("take_left",[this](Context& ctx){
                standard_sub_process(ctx); 
                take_left(ctx.sub(),ctx.node().getInt(0));
            });
            add_function("take_right",[this](Context& ctx){
                standard_sub_process(ctx); 
                take_right(ctx.sub(),ctx.node().getInt(0));
            });

            add_function("col_by_label",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t poolidx = ctx.node().getInt(0);
                std::string label = ctx.node().getString(1).to_std();
                ColCol& pool = types[poolidx];
                for(int i=0;i<pool.length();i++) {
                    if(pool[i].label==label) {
                        Ptr p(&types,poolidx,i,0);
                        ctx.node().value().set((void*)&p);
                        return;
                    }
                }
            },sizeof(Ptr),ptr_id);


            //An experiment
                // uint32_t query_id = make_registering_tokenized_keyword("query");
                // uint32_t queryend_id = make_tokenized_keyword("endquery");
                // uint32_t query_for_id = make_tokenized_keyword("for",reg_id("query_for"),query_id);
                // uint32_t query_in_id = make_tokenized_keyword("in",reg_id("query_in"),query_id);
                
                // tokenizer_state_functions[queryend_id] = [this](Context& ctx){
                //     tokenized_keywords.clear(); 
                //     for(auto& f : token_registers[0]) {f();}
                //     ctx.state(0); at_x-=1.0f; --ctx.index();
                // };
            
            //The new form
                register_ptr_alias(query_id);
                register_YAPA_type("Query",1,query_id);
                add_function("makeQuery",[this](Context& ctx){
                    standard_sub_process(ctx);
                    Col& sortcol = ctx.node().value().data_col();
                    sortcol.clear();
                    Ptr target = ctx.node().getPtr(0);
                    // print("Making a query to ",Ptr_to_string(target,3));
                    Col& datacol = resolve_to_col(target); 
                    uint32_t datatype = datacol.tag;
                    for(int i=0;i<datacol.length();i++) {
                        Ptr sortptr = target; sortptr.sidx = i;
                        sortcol.push((void*)&sortptr);
                    }
                    ctx.node().value().sub_type(datatype);
                },sizeof(Ptr),query_id);

                overload_type(query_id,".'sort'(string)","QUERY_SORT",make_global_value(query_id,sizeof(Ptr)),[this](Context& ctx){
                    standard_sub_process(ctx);
                    uint32_t datatype = ctx.node().left().value().sub_type();
                    if(datatype==0) { //Kludge
                        Col& datacol = resolve_to_col(ctx.node().left().getPtr()); 
                        datatype = datacol.tag;
                    }

                    Col& sortcol = ctx.node().left().value().data_col();
                    if(sortcol.heterogenous) {sortcol.heterogenous = false;} //No idea how this is happening when we refrence query in overloads, investigate and fix later
                    //Okay, overloads are just broken for query, when I actually need them I'll do a deeper dive.
                    std::string sortkind = ctx.node().right().getString(0).to_std();

                    ctx.node().value(ctx.node().left().value());
                    
                    std::function<bool(Ptr&,Ptr&)> func = nullptr;

                    if(sortkind=="asc"){
                        if(datatype==int_id) {
                            func = [this](Ptr& a, Ptr& b){
                                return *(int*)resolve_ptr(a) < *(int*)resolve_ptr(b);
                            };
                        } else if(datatype==float_id) {
                            func = [this](Ptr& a, Ptr& b){
                                return *(float*)resolve_ptr(a) < *(float*)resolve_ptr(b);
                            };
                        } else if(datatype==string_id) {
                            func = [this](Ptr& a, Ptr& b){
                                Ptr a1 = *(Ptr*)resolve_ptr(a);
                                Ptr b1 = *(Ptr*)resolve_ptr(b);
                                return strcmp(
                                    (const char*)resolve_to_col(a1).sget(a1.sidx),
                                    (const char*)resolve_to_col(b1).sget(b1.sidx)
                                ) < 0;
                            };
                        }
                    }
                    else if(sortkind=="desc"){
                        if(datatype==int_id) {
                            func = [this](Ptr& a, Ptr& b){
                                return *(int*)resolve_ptr(a) > *(int*)resolve_ptr(b);
                            };
                        } else if(datatype==float_id) {
                            func = [this](Ptr& a, Ptr& b){
                                return *(float*)resolve_ptr(a) > *(float*)resolve_ptr(b);
                            };
                        } else if(datatype==string_id) {
                            func = [this](Ptr& a, Ptr& b){
                                Ptr a1 = *(Ptr*)resolve_ptr(a);
                                Ptr b1 = *(Ptr*)resolve_ptr(b);
                                return strcmp(
                                    (const char*)resolve_to_col(a1).sget(a1.sidx),
                                    (const char*)resolve_to_col(b1).sget(b1.sidx)
                                ) > 0;
                            };
                        }
                    } else if(sortkind=="none") {
                        func = [this](Ptr& a, Ptr& b){
                            return false;
                        };
                    }

                    std::sort((Ptr*)sortcol.storage, (Ptr*)sortcol.storage + sortcol.length(),
                    [func](Ptr& a, Ptr& b){
                        return func(a,b);
                    });

                });

                overload_type(query_id,".'asIndexString'","QUERY_ASINDEXSTRING",make_global_value(string_id,sizeof(Ptr),0,char_id,1),[this](Context& ctx){
                    standard_sub_process(ctx);
                    Col& sortcol = ctx.node().left().value().data_col();
                    string output = resolve_string_ticket(ctx.node());
                    output.col().clear();
                    output.push("[");
                    for(int i=0;i<sortcol.length();i++) {
                        output.push(std::to_string((*(Ptr*)sortcol[i]).sidx));
                        if(i<sortcol.length()-1) output.push(",");
                        else output.push("]");
                    }
                });

            add_function("recycle_node",[this](Context& ctx){
                standard_sub_process(ctx);
                Node n = ctx.node().getNode(0);
                recycle_node(n);
            });

            add_function("newline",[this](Context& ctx){
                uspan->newline(children_to_string(ctx));
            });
            add_function("endline",[this](Context& ctx){
                uspan->endline();
            });
            add_function("log",[this](Context& ctx){
                uspan->log(children_to_string(ctx));
            });
            add_function("udump",[this](Context& ctx){
                uspan->print_all();
            });
            add_function("uprofilers",[this](Context& ctx){
                uspan->print_all_profilers();
            });
            add_function("ureset_profilers",[this](Context& ctx){
                uspan->profilers.clear();
            });
            add_function("ussw",[this](Context& ctx){ //uspan_setup_standard_watcher
                setup_uspan_standard_watchers();
            });
            add_function("ursw",[this](Context& ctx){ //uspan_remove_standard_watcher
                for(int i=0;i<watchers.length();i++) {if(watchers[i].label=="uspan_core") watchers.removeAt(i); break;}
            });
            add_function("uscw",[this](Context& ctx){ //uspan_setup_crash_watcher
                setup_crash_watchers();
            });
            add_function("urcw",[this](Context& ctx){ //uspan_remove_crashwatcher
                for(int i=0;i<watchers.length();i++) {if(watchers[i].label=="crash") watchers.removeAt(i); break;}
            });
            add_function("ures",[this](Context& ctx){ //uspan_restart
                uspan->restart();
            });
            add_function("utg",[this](Context& ctx){ //uspan_time_get
                string output = resolve_string_ticket(ctx.node());
                output = ftime(uspan->get_root_time());
            },sizeof(Ptr),string_id);
            add_function("uts",[this](Context& ctx){ //uspan_time_start
                uspan->restart_root_time();
            });
            add_function("ute",[this](Context& ctx){ //uspan_time_end
                string output = resolve_string_ticket(ctx.node());
                output = ftime(uspan->end_root_time());
            },sizeof(Ptr),string_id);

            add_function("tstart",[this](Context& ctx){ //uspan_time_start
                uspan->start_timer(children_to_string(ctx));
            });
            add_function("ttime",[this](Context& ctx){ //uspan_time_end
                string output = resolve_string_ticket(ctx.node());
                output = ftime(uspan->get_time(children_to_string(ctx)));
            },sizeof(Ptr),string_id);
            add_function("ttime_s",[this](Context& ctx){
                int time = (int)uspan->timers.get(children_to_string(ctx)).time_s();
                ctx.node().value().set((void*)&time);
            },4,int_id);
            add_function("tstop",[this](Context& ctx){ //uspan_time_end
                string output = resolve_string_ticket(ctx.node());
                output = ftime(uspan->end_timer(children_to_string(ctx)));
            },sizeof(Ptr),string_id);
            add_function("tstopp",[this](Context& ctx){ //uspan_time_end + print
                std::string str = children_to_string(ctx);
                print(str,": ",ftime(uspan->end_timer(str)));
            });

            add_function("green",[this](Context& ctx){
                resolve_string_ticket(ctx.node()) = green(children_to_string(ctx));
            },sizeof(Ptr),string_id);
            add_function("red",[this](Context& ctx){
                resolve_string_ticket(ctx.node()) = red(children_to_string(ctx));
            },sizeof(Ptr),string_id);
            add_function("blue",[this](Context& ctx){
                resolve_string_ticket(ctx.node()) = blue(children_to_string(ctx));
            },sizeof(Ptr),string_id);
            add_function("yellow",[this](Context& ctx){
                resolve_string_ticket(ctx.node()) = yellow(children_to_string(ctx));
            },sizeof(Ptr),string_id);

            add_function("unit_has_arg",[this](Context& ctx){
                standard_sub_process(ctx);
                std::string arg = ctx.node().getString(0).to_std();
                bool b = uargs.has(arg);
                ctx.node().set((void*)&b);
            },1,bool_id);

            add_function("unit_get_arg",[this](Context& ctx){
                standard_sub_process(ctx);
                std::string arg = ctx.node().getString(0).to_std();
                Value n = ctx.node();
                string output = resolve_string_ticket(ctx.node());
                for(std::string& a : uargs) {
                    if(a.find(arg) == 0) {
                        output = a.substr(arg.length()); // everything after the prefix
                        break;
                    }
                }
            },sizeof(Ptr),string_id);
            

            tokenizer_state_functions[comment_brace] = [this](Context& ctx) {
                char c = ctx.source().at(ctx.index());
                if(c == '\n') {
                    at_y += 1.0f;
                    at_x = -1.0f;
                    ctx.node().type(comment_id);
                    ctx.state(0);
                } else {
                    ctx.node().name().push(c);
                }
            };


            tokenizer_state_functions[precompile_brace] = [this](Context& ctx) {
                char c = ctx.source().at(ctx.index());

                if(ctx.node().quals().empty()) {
                    Node open_token = copy_as_token(ctx.node());
                    ctx.node().quals() << open_token;
                    ctx.node().type(precompiling_id);
                    ctx.node().name().col().clear();
                    ctx.node().x(at_x);
                    ctx.node().y(at_y);
                }

                if(c == '#'&&(ctx.index()+1<ctx.source().length()&&ctx.source().at(ctx.index()+1)=='#')) {
                    Node closer = copy_as_token(ctx.node().quals()[0]);
                    closer.x(at_x); closer.y(at_y);
                    ctx.node().quals() << closer;

                    ctx.state(0);
                    //ctx.result().removeAt(ctx.index());
                    ctx.index()++;
                    at_x+=1.0f;

                    std::string oldsrc = ctx.source().to_std(); //Remember to just fix the source in context (when I'm not trying to ship a prototype)

                    // list<Watcher> watcher_daycare; //We don't log things like precompiling stages (for now)
                    // watcher_daycare << watchers;
                    // watchers.clear();

                    std::string oldlabel = unit_label;
                    unit_label = oldlabel+"pc";

                    float old_at_x = at_x; float old_at_y = at_y;
                    at_x = ctx.node().quals()[0].x(); at_y = ctx.node().quals()[0].y(); at_z = ctx.node().quals()[0].z();
                    Node root = tokenize(ctx.node().name().to_std(),ctx.root());
                    ctx.node().name().col().clear(); //To avoid stinking up the nodenet and memory dump
                    compile(root,false);
                    at_x = old_at_x; at_y = old_at_y;
                    start_logged_stage(x_handlers);
                    standard_travel_pass(root);
                    end_logged_stage();

                    unit_label = oldlabel;
                    //watchers << watcher_daycare; //Restore watchers

                    ctx.node().scopes() << root;

                    ctx.source(oldsrc);
                } else if(c=='\n') {
                    at_y += 1.0f; at_x = -1.0f;
                    ctx.node().name().push(c);
                }
                else {
                    ctx.node().name().push(c);
                }
            };

            uint32_t include_id = make_tokenized_keyword("include");
            tokenizer_state_functions[include_id] = [this](Context& ctx){
                char c = ctx.source().at(ctx.index());
                if(c=='\n'||c==';') {
                    std::string path = ctx.node().name().to_std().substr(8);
                    try {
                        std::string source = readFile(path);
                        float old_at_x = at_x; float old_at_y = at_y; float old_at_z = at_z;
                        at_x = 0.0f; at_y = 0.0f; last_z++; at_z = last_z;
                        Node root = process(source);
                        for(int i=0;i<root.children().length();i++) {
                            ctx.result().push(root.children()[i]);
                        }
                        at_x = old_at_x; at_y = old_at_y; at_z = old_at_z;
                    } catch(std::exception& e) {
                        throw_error("Bad path in include: ",path);
                    }
                    ctx.index()--;
                    ctx.state(0);
                } else { //Consume the path
                    ctx.node().name().push(c);
                }
            };

            r_handlers[to_unary_id(hash_id)] = [this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root(),int_id));
                resolve_overload(ctx);
            };
            x_handlers[to_unary_id(hash_id)] = [this](Context& ctx){
                Node c = ctx.node().children()[0];
                std::string search_for = c.name().to_std();
                uint32_t type = 0;
                type = labels_lookup.getOrDefault(c.name().to_std(),type);
                ctx.node().value().set((void*)&type);
            };

            int l_lbp = 18; int l_rbp = 18;
            //Double check what the precedence for these should be later
            uint32_t label_type_combo = add_binding_unary_token_combo("LABEL_TYPE",l_lbp,l_rbp,'L','#');
            r_handlers[label_type_combo] = [this](Context& ctx){
                standard_sub_process(ctx); 
                ctx.node().value(make_value(ctx.root(),string_id,sizeof(Ptr)));  
                //:/ 
            };
            x_handlers[label_type_combo] = [this](Context& ctx){
                standard_sub_process(ctx);
                Node c = ctx.node().children()[0];
                string output = resolve_string_ticket(ctx.node());
                uint32_t type = *(int*)c.value().get();
                output = labels[type];
            };

            uint32_t node_type_combo = add_binding_unary_token_combo("NODE_TYPE",l_lbp,l_rbp,'N','#');
            r_handlers[node_type_combo] = [this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root(),int_id));
                //:/
            };
            x_handlers[node_type_combo] = [this](Context& ctx){
                standard_sub_process(ctx);
                Node c = ctx.node().children()[0];
                uint32_t type = c.type();
                ctx.node().value().set((void*)&type);
            };
            uint32_t label_node_type_combo = add_binding_unary_token_combo("LABEL_NODE_TYPE",l_lbp,l_rbp,'S','N','#');
            r_handlers[label_node_type_combo] = [this](Context& ctx){
                standard_sub_process(ctx); 
                ctx.node().value(make_value(ctx.root(),string_id,sizeof(Ptr)));  
                //:/
            };
            x_handlers[label_node_type_combo] = [this](Context& ctx){
                Node c = ctx.node().children()[0];
                string output = resolve_string_ticket(ctx.node());
                uint32_t type = c.type();
                output = labels[type];
            };
            uint32_t value_type_combo = add_binding_unary_token_combo("VALUE_TYPE",l_lbp,l_rbp,'V','#');
            r_handlers[value_type_combo] = [this](Context& ctx){                 
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root(),int_id));
                //:/
            };
            x_handlers[value_type_combo] = [this](Context& ctx){
                Node c = ctx.node().children()[0];
                uint32_t type = 0;
                if(is_live(c.value())) {
                    type = c.value().type();
                }
                ctx.node().value().set((void*)&type);
            };
            uint32_t label_value_type_combo = add_binding_unary_token_combo("LABEL_VALUE_TYPE",l_lbp,l_rbp,'S','V','#');
            r_handlers[label_value_type_combo] = [this](Context& ctx){
                standard_sub_process(ctx); 
                ctx.node().value(make_value(ctx.root(),string_id,sizeof(Ptr)));  
                //:/
            };
            x_handlers[label_value_type_combo] = [this](Context& ctx){
                Node c = ctx.node().children()[0];
                string output = resolve_string_ticket(ctx.node());
                uint32_t type = 0;
                if(is_live(c.value())) {
                    type = c.value().type();
                }
                output = labels[type];
            };

            uint32_t info_value_combo = add_binding_unary_token_combo("INFO_VALUE",l_lbp,l_rbp,'I','V','#');
            r_handlers[info_value_combo] = [this](Context& ctx){
                standard_sub_process(ctx); 
                ctx.node().value(make_value(ctx.root(),string_id,sizeof(Ptr)));  
                //:/ 
            };
            x_handlers[info_value_combo] = [this](Context& ctx){
                Node c = ctx.node().children()[0];
                string output = resolve_string_ticket(ctx.node());
                output = value_info(c.value());
            };

            add_function("deadptr",[this](Context& ctx){
                ctx.node().value().set((void*)&deadptr);
            },sizeof(Ptr),ptr_id);
            add_function("deadnode",[this](Context& ctx){
                ctx.node().value().set((void*)&deadptr);
            },sizeof(Ptr),node_id);
            add_function("pool_info",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t poolid = *(int*)ctx.node().children()[0].value().get();
                string output = resolve_string_ticket(ctx.node());
                output = pool_info(poolid);
            },sizeof(Ptr),string_id);
            add_function("unit_info",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                output = unit_info();
            },sizeof(Ptr),string_id);
            add_function("ptr_info",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                Ptr ptr = ctx.node().getPtr(0);
                Col& col = resolve_to_col(ptr);
                output="Ptr: "+capture_ptr(ptr)+" Size: "+std::to_string(col.size)+" Cap: "+std::to_string(col.capacity)
                +"\nEsize: "+std::to_string(col.element_size)+" Len: "+std::to_string(col.length())+" Tag: "+labels[col.tag]+"["+std::to_string(col.tag)+"]";
            },sizeof(Ptr),string_id);

            x_handlers[to_prefix_id(global_qual)] = [this](Context& ctx){
                if(ctx.node().type()==var_decl_id) {
                    value_col vcol(uid,unitdata_col,global_value_table_idx);
                    vcol.put(ctx.node().name().to_std(),ctx.value());
                } else if(ctx.node().type()==func_decl_id) {
                    node_col ncol(uid,unitdata_col,global_node_table_idx);
                    ncol.put(ctx.node().name().to_std(),ctx.node().scopes()[0]);
                    value_col vcol(uid,unitdata_col,global_value_table_idx);
                    vcol.put(ctx.node().name().to_std(),ctx.value());
                }
            };
           
            r_handlers[ctx_id] = [this](Context& ctx){
                ctx.node().value(make_value(ctx.root(),context_id,sizeof(Ptr)));
                // ctx.node().value().quals().push(make_node(ctx.node(),live_qual));
            };
            x_handlers[ctx_id] = [this](Context& ctx){
                if(is_live(ctx.sub())) {
                    Context sctx = ctx.sub();
                    ctx.node().value().set((void*)&sctx);
                } else {
                    throw_error("No valid sub context for ctx to bind to");
                }
            };
            r_handlers[lctx_id] = [this](Context& ctx){
                ctx.node().value(make_value(ctx.root(),context_id,sizeof(Ptr)));
                ctx.node().value().quals().push(make_node(ctx.node(),live_qual));
            };
            x_handlers[lctx_id] = [this](Context& ctx){
                ctx.node().value().set((void*)&ctx);
            };



            add_function("to_color_string",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                output = color_string(value_as_string(ctx.node().children()[0].value()));
            },sizeof(Ptr),string_id);
            add_function("to_snake_case",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                std::string str = children_to_string(ctx);
                for(char& c : str) {
                    if(c == ' ' || c == '-') {
                        c = '_';
                    } else {
                        c = std::tolower(c);
                    }
                }
                output = str;
            },sizeof(Ptr),string_id);

            r_handlers[labels_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root(),string_id,sizeof(Ptr)));
                Ptr ticket = get_ticket(data_store_id,1,char_id);
                ctx.node().value().set((void*)&ticket);
                //:/
            };
            x_handlers[labels_id] = [this](Context& ctx){
                if(!ctx.node().children().empty()) {
                    standard_sub_process(ctx);
                    string label(*(Ptr*)ctx.node().value().get());
                    uint32_t p = *(uint32_t*)ctx.node().children()[0].value().get();
                    label = labels[p]; 
                }
            };

            r_handlers[to_type_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root(),int_id));
                ctx.node().value().init_data();
                //:/
            };
            x_handlers[to_type_id] = [this](Context& ctx){
                //Add caching for this later
                standard_sub_process(ctx);
                std::string search_for = string(*(Ptr*)ctx.node().children()[0].value().get()).to_std();
                for(auto e : labels.entrySet()) {
                    if(e.value == search_for) {
                        ctx.node().value().set((void*)&e.key);
                        return;
                    }
                }
            };

            // x_handlers[make_tokenized_keyword("make_value")] = [this](Context& ctx){
            //     standard_sub_process(ctx);
            //     int type = *(int*)ctx.node().children()[0].value().get();
            //     int size = *(int*)ctx.node().children()[1].value().get();
            //     ctx.sub().node().value(make_value(type,size));
            //     ctx.sub().node().value().init_data();
            // };


            s_handlers[string_id] = [this](Context& ctx){
                if(ctx.index()+1>=ctx.result().length()) return;

                Node right = ctx.result()[ctx.index()+1];
                if(right.type()==lbrace_id) {
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                    ctx.node().quals() << copy_as_token(ctx.node().children().last());
                    ctx.node().type(node_block_id);
                    ctx.node().children().last().name(ctx.node().name().to_std());
                    ctx.node().children().last().x(-1.0f); ctx.node().children().last().y(-1.0f);
                }
            };
            t_handlers[node_block_id] = [this](Context& ctx){
                for(auto e : labels.entrySet()) {
                    if(e.value==ctx.node().name().to_std()) {
                        ctx.node().sub_type(e.key);
                        break;
                    }
                }
                if(ctx.node().sub_type()==0) {
                    print(red("node_block:t_handler unrecognized node type: "+ctx.node().name().to_std()));
                }
            };
            x_handlers[node_block_id] = [this](Context& ctx){
                ctx.state(standard_travel_pass(ctx.node().scopes()[0]));
            };

            r_handlers[in_id] = [this](Context& ctx){
                if(!ctx.node().children().empty()&&is_live(ctx.node().in_scope())&&is_live(ctx.node().in_scope().owner())) {
                    ctx.node().quals() << copy_as_token(ctx.node());
                    ctx.node().x(-1.0f); ctx.node().y(-1.0f);
                    ctx.node().name("in "+ctx.node().children()[0].name().to_std()+" "+labels[ctx.node().in_scope().owner().sub_type()]);
                    if(!ctx.node().scopes().empty()) {
                        ctx.node().scopes()[0].name(ctx.node().name().to_std());
                    }
                }
            };
            x_handlers[in_id] = [this](Context& ctx){
                Node this_node = ctx.node();
                uint32_t target_type = ctx.node().in_scope().owner().sub_type();
                std::string stage_name = ctx.node().children()[0].name().to_std();
                if(!stages.hasKey(stage_name)) {
                    print(red("in_id:x_handler unknown stage "+stage_name));
                    return;
                }
                g_ptr<Stage> stage = stages.get(stage_name);
                (*stage)[target_type] = [this,this_node](Context& ctx) mutable {
                    g_ptr<Stage> old_stage = active_stage;

                    start_stage(x_handlers);
                    standard_travel_pass(this_node.scopes()[0],ctx);
                    start_stage(old_stage);
                    
                };
                Node target_scope = this_node.scopes()[0];
                types[handler_type_id][target_type].put(stage_name,(void*)&target_scope);
            };

            n_handlers[on_id] = [this](Context& ctx){ //Add a proper n_take_right later, like we had in GDSL
                ctx.index()++;
                while(ctx.result().get(ctx.index()).type()!=lbrace_id) {
                    ctx.node().children().push(ctx.result().take(ctx.index()));
                }
            };
            x_handlers[on_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t target_type = ctx.node().in_scope().owner().sub_type();
                string instr = resolve_string_ticket(ctx.node().children()[0]);

                Value v = deadptr;
                if(ctx.node().children().length()>1) {
                    v = ctx.node().children()[1].value();
                }

                Node this_node = ctx.node();
                overload_type(target_type, instr.to_std(), instr.to_std()+"_overload", v, [this, this_node](Context& ctx) mutable {
                    g_ptr<Stage> old_stage = active_stage;
                    start_stage(x_handlers);
                    standard_travel_pass(this_node.scopes()[0], ctx);
                    start_stage(old_stage);
                });
            };

            s_handlers[if_id] = [this](Context& ctx){
                if(ctx.index()+1>=ctx.result().length()) return;

                Node right = ctx.result()[ctx.index()+1];

                if(right.type()==lbrace_id) {
                    ctx.node().children() << ctx.result().take(ctx.index()+1);
                } else if(is_live(right)) {
                    ctx.index()++;
                    process_node(ctx,right);
                    ctx.index()--;
                    Node newscope = make_node(ctx.node(),scope_id);
                    newscope.name() = ctx.node().name().to_std();
                    ctx.node().scopes() << newscope;
                    newscope.owner(ctx.node());
                    place_node_in_scope(right,newscope);
                    newscope.children() << ctx.result().take(ctx.index()+1);
                }
            };
            s_handlers[else_id] = s_handlers[if_id];

            x_handlers[if_id] = [this](Context& ctx) {
                standard_sub_process(ctx);
                CHECK_ERROR("Error while evaluating children of if");
                if(!is_live(ctx.node().c0().value())) {
                    throw_error("Child of if has no value");
                    return;
                }
                if(is_val_truthy(ctx.node().c0().value())) {
                    ctx.state(standard_travel_pass(ctx.node().scopes()[0],ctx.sub()));
                }
                else if(ctx.node().scopes().length()>1) {
                    ctx.state(standard_travel_pass(ctx.node().scopes()[1],ctx.sub()));
                }
            };
            t_handlers[else_id] = [this](Context& ctx) {
                if(ctx.index()>0) {
                    Node left_if = deadptr;      
                    if(ctx.left().type()==if_id) {
                        left_if = ctx.left();
                        while(left_if.scopes().length()==2) { //To chain else ifs
                            Node lscope = left_if.scopes()[1];
                            if(!lscope.children().empty()) {
                                if(lscope.children()[0].type()==if_id) {
                                    left_if = lscope.children()[0];
                                }
                            }
                        }
                    }
                    if(is_live(left_if)) {
                        ctx.node().scopes()[0].owner(left_if);
                        left_if.scopes() << ctx.node().scopes()[0];
                        left_if.quals() << turn_into_token(ctx.node());
                        ctx.result().removeAt(ctx.index());
                        ctx.index()--;
                    } 
                }
            };
            

            uint32_t catch_id = add_function("catch",[this](Context& ctx){
                if(ERROR_FLAG) {
                    catch_pass_error(ctx,false);
                }
                if(UERROR_FLAG) {
                    ctx.state(standard_travel_pass(ctx.node().scopes()[0],ctx.sub()));
                }
            });
            s_handlers[catch_id] = s_handlers[if_id];

            r_handlers[while_id] = [this](Context& ctx) {
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root()));
            };
            x_handlers[while_id] = [this](Context& ctx) {
                while(true) {
                    DEBUG_ONLY(if(ERROR_FLAG){log(red("Attempted to execute while while another error was flagged")); return;})
                    process_node(ctx, ctx.node().children()[0]);
                    if(!is_val_truthy(ctx.node().c0().value()))break;
                    uint32_t result = standard_travel_pass(ctx.node().scopes()[0], ctx.sub());
                    if(result > 0) {
                        uint32_t kind = result % 4;
                        if(kind == 2 || kind == 3) {//Break or continue
                            if(result>=4) {
                                result -= 4;//Consume one magnitude
                                ctx.state(result);//And propagate up
                            } 
                            if(kind == 2) {break;} //Otherwise break away
                            //Continue will fall through here, after consuming the magnitude
                        } else { //If it's a return, pass it up
                            ctx.state(result);
                            break;
                        }
                    }
                }
            };         

            t_handlers[for_id] = [this](Context& ctx){
                for(int i=0;i<ctx.node().children().length();i++) {
                    place_node_in_scope(ctx.node().children()[i],ctx.node().scopes()[0]);
                }
            };
            r_handlers[for_id] = [this](Context& ctx) {
                standard_sub_process(ctx);
                ctx.node().scopes()[0].value(make_root_value(ctx.root()));
            };
            x_handlers[for_id] = [this](Context& ctx) {
                process_node(ctx, ctx.node().children()[0]);
                Node scope = ctx.node().scopes()[0];
                scope.value().loc(0);
                while(true) {
                    process_node(ctx, ctx.node().children()[1]);
                    DEBUG_ONLY(if(ERROR_FLAG) {return;})
                    if(!is_val_truthy(ctx.node().c1().value()))break;
                    scope.value().loc(scope.value().loc()+1); //This starts at 1 because function calls also start it at one
                    uint32_t result = standard_travel_pass(scope, ctx.sub());
                    process_node(ctx, ctx.node().children()[2]);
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

            make_tokenized_keyword("hide_block",hide_block_id);
            x_handlers[hide_block_id] = [this](Context& ctx) {
                ctx.state(standard_travel_pass(ctx.node().scopes()[0],ctx.sub()));
            };

            add_function("read_file",[this](Context& ctx){
                standard_sub_process(ctx);
                string output = resolve_string_ticket(ctx.node());
                string path = ctx.node().getString(0);
                CHECK_ERROR("Bad string argument in read_file");
                try {
                    std::string info = readFile(path.to_std());
                    output = info;
                } catch(std::exception& e){
                    print(red("script:read_file file not found: "),path.to_std());
                    output = "";
                }
            },sizeof(Ptr),string_id);
            add_function("file_exists",[this](Context& ctx){
                standard_sub_process(ctx);
                string path = ctx.node().getString(0);
                CHECK_ERROR("Bad string argument in file_exists");
                std::ifstream f(path.to_std());
                bool b = f.good();
                ctx.node().value().set((void*)&b);
            },1,bool_id);

            r_handlers[compile_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                ctx.node().value(make_value(ctx.root(),node_id,sizeof(Ptr)));
                Ptr ticket = make_node(ctx.node());
                ctx.node().value().set((void*)&ticket);
                //:/
            };
            x_handlers[compile_id] = [this](Context& ctx){
                standard_sub_process(ctx);
                std::string source = ctx.node().getString(0).to_std();
                float old_at_x = at_x; float old_at_y = at_y; float old_at_z = at_z;
                at_x = 0.0f; at_y = 0.0f; last_z++; at_z = last_z;
                Node root = process(source);
                Node inscope = ctx.node().in_scope();
                root.z(at_z);
                at_x = old_at_x; at_y = old_at_y; at_z = old_at_z;
                compile(root);
                start_logged_stage(x_handlers);
                ctx.node().value().set((void*)&root);
                end_logged_stage();
            };
         


            // t_handlers[precompiling_id] = [this](Context& ctx){
            //     Node croot = ctx.node().scopes()[0];
            //     Col& vt = croot.value_table().col();
            //     for(int i=0;i<vt.length();i++) {
            //         ctx.root().value_table().put(((QString&)vt.cells[i]).to_std(),*(Value*)vt[i]);
            //     }
            // };
            m_handlers[precompiling_id] = [this](Context& ctx){ctx.node().scopes()[0].owner(ctx.node());}; //To restore visibility

            n_handlers.default_function = [this](Context& ctx){standard_sub_process(ctx);};

            e_handlers.default_function = [this](Context& ctx){
                if(!ctx.node().scopes().empty()&&ctx.node().scopes()[0].owner()==ctx.node()) {
                    e_scoped_handler(ctx);
                    return;
                }

                if(!is_live(ctx.node().value())) {ctx.node().quals().push(make_node(ctx.node(),live_qual));} //For debug things and such

                if(is_node_opperator(ctx.node())) {
                    if(ctx.node().children().length()==2) {
                        e_stage_binary_handler(ctx);
                    } else if(ctx.node().children().length()==1) {
                        ctx.node().value((ctx.node().children()[0].value())); 
                    }
                }
                standard_sub_process(ctx);
            };
            e_handlers[var_decl_id] = [this](Context& ctx){}; //Doing nothing
            e_handlers[equals_id] = [this](Context& ctx){
                e_stage_assignment_handler(ctx);
                standard_sub_process(ctx);
            };
            e_handlers[func_call_id] = [this](Context& ctx){
                if(ctx.node().has_qual(live_qual)) {
                    for(int i=0;i<ctx.node().children().length();i++) {
                        Node c = ctx.node().children().get(i);
                        if(is_live(c.value())&&!c.has_qual(live_qual)) {
                            c.value().quals().push(make_node(ctx.node(),live_qual));
                        }
                    }
                }
                standard_sub_process(ctx);
            };
            e_handlers[return_id] = [this](Context& ctx){
                if(ctx.node().has_qual(live_qual)) {
                    for(int i=0;i<ctx.node().children().length();i++) {
                        Node c = ctx.node().children().get(i);
                        if(is_live(c.value())&&!c.has_qual(live_qual)) {
                            c.value().quals().push(make_node(ctx.node(),live_qual));
                        }
                    }
                }
                standard_sub_process(ctx);
            };
            e_handlers[print_id] = [this](Context& ctx){
                ctx.node().value().quals().push(make_node(ctx.node(),gatekeeper_qual));
                ctx.node().value().quals().push(make_node(ctx.node(),live_qual));
                value_col subvals = ctx.node().value().sub_values();
                gather_all_values_in_scope(subvals,ctx.node());
                fire_quals(ctx,ctx.node().value());
                standard_sub_process(ctx);
            };
            e_handlers[to_prefix_id(gatekeeper_qual)] = [this](Context& ctx){
                for(int i=0;i<ctx.value().sub_values().length();i++) {
                    Value v = ctx.value().sub_values().get(i);
                    if(!v.has_qual(live_qual)) {v.quals().push(make_node(ctx.node(),live_qual));}
                }
            };

            t_handlers[native_id] = [this](Context& ctx){
                ctx.node().value(make_root_value(ctx.node(),object_id,sizeof(Ptr)));
                if(ctx.node().scopes().empty()) { 
                    standard_sub_process(ctx);
                } else {
                    for(int i=0;i<ctx.node().children().length();i++) {
                        place_node_in_scope(ctx.node().children()[i],ctx.node().scopes()[0]);
                    }
                }
            };
            x_handlers[native_id] = [this](Context& ctx){
                if(ctx.node().scopes().empty()) {
                    throw_error("Native requires a scope");
                    return;
                }
                Ptr obj = resolve_ticket(ctx.node(),sizeof(Ptr),object_id);
                Node scope = ctx.node().scope();    
                if(!is_live(scope.value())){
                    scope.value(make_value(ctx.node().value())); 
                    scope.value().loc(0);
                }
                value_col subvals = scope.value().sub_values();
                if(subvals.empty()) {gather_all_values_in_scope(subvals,scope);}

                if(resolve_to_col(obj).empty()) {
                    Ptr codeptr = get_ticket(obj,sizeof(Ptr),collection_id);
                        Ptr codecolptr = get_ticket(obj,4,int_id);
                        resolve_to_col(codeptr).push((void*)&codecolptr);
                    resolve_to_col(obj).put("Code",(void*)&codeptr);
    
                    Ptr frameptr = get_ticket(obj,sizeof(Ptr),collection_id);
                        Ptr framesubptr = scope.value().sub_values_ptr();
                        framesubptr.make_weak();
                        resolve_to_col(frameptr).push((void*)&framesubptr);
                    resolve_to_col(obj).put("Frame",(void*)&frameptr);
                }
    
                Ptr old_out = ctx.out_ptr();
                ctx.out(obj.make_weak());
                    
                Stage* old_stage = active_stage;
                start_logged_stage(i_handlers);
                standard_travel_pass(scope,ctx);
                end_logged_stage();
    
                active_stage = old_stage;
                ctx.out(old_out);
    
            };
           

            add_function("compute_percent",[this](Context& ctx){
                standard_sub_process(ctx);
                int total = ctx.node().getInt(0);
                int share = ctx.node().getInt(1);
                float f = (total > 0) ? (float)share / (float)total * 100.0f : 0.0f;
                ctx.node().value().set((void*)&f);
            },4,float_id);

            // add_function("strip_compiled_unit",[this](Context& ctx){
            //     print("Precompaction:\n",unit_info());
            //     ColCol& nodes = types[node_type_id];
            //     print("Traversing nodes");
            //     for(uint32_t i=0;i<nodes.length();i++) {
            //         Node n = Ptr(&types,node_type_id,i,0);
            //         if(n.type()!=string_id&&n.mute()) { //So we don't delete multiline strings, just tokens
            //             recycle_node(n);
            //         }
            //     }
            //     print("Pruning empty stores");
            //     ColCol& children = types[children_store_id];
            //     for(uint32_t i=0;i<children.length();i++) {
            //         if(children[i].empty()) Acorn::recycle_column(children,i);
            //     }
            //     ColCol& quals = types[quals_store_id];
            //     for(uint32_t i=0;i<quals.length();i++) {
            //         if(quals[i].empty()) Acorn::recycle_column(quals,i);
            //     }
            //     ColCol& subvals = types[sub_value_store_id];
            //     for(uint32_t i=0;i<subvals.length();i++) {
            //         if(subvals[i].empty()) Acorn::recycle_column(subvals,i);
            //     }
            //     ColCol& scopes = types[scopes_store_id];
            //     for(uint32_t i=0;i<scopes.length();i++) {
            //         if(scopes[i].empty()) Acorn::recycle_column(scopes,i);
            //     }
            //     print("Proccing gen");
            //     for(uint32_t p=0;p<types.length();p++) {
            //         for(uint32_t i=0;i<types[p].length();i++) {
            //             opperate_on_ptrs(types[p][i],[this](Ptr& ptr){
            //                 if(is_live(ptr)) {
            //                     if(resolve_to_col(ptr).gen!=ptr.gen){
            //                         ptr = deadptr;
            //                     }
            //                     if(ERROR_FLAG) {
            //                         ERROR_FLAG = false;
            //                         print("ERROR ON: ",capture_ptr(ptr));
            //                     }
            //                 }
            //             });
            //         }
            //     }
            //     //dump_unit(true);
            //     print("Preparing");
            //     prepare_subunit_for_compaction(types);
            //     // dump_text("\n\n==PREPED FOR COMPACTION==\n\n");
            //     // dump_unit(false);
            //     print("Culling");
            //     for(uint32_t i=0;i<nodes.length();i++) {
            //         if(types[node_type_id][i].live) {
            //             Node n = Ptr(&types,node_type_id,i,0);
            //             if(is_live(n.quals())) {
            //                 for(int q=n.quals().length()-1;q>=0;q--) {
            //                     if(!is_live(n.quals()[q])) n.quals().removeAt(q);
            //                 }
            //             }
            //             if(is_live(n.children())) {
            //                 for(int c=n.children().length()-1;c>=0;c--) {
            //                     if(!is_live(n.children()[c])) n.children().removeAt(c);
            //                 }
            //             }
            //         }
            //     }
            //     print("Compacting");
            //     compact(types);
            //     print("Aliasing dead collections");
            //     Ptr child_alias = get_ticket(children_store_id,sizeof(Ptr),node_id);
            //     Ptr qual_alias = get_ticket(quals_store_id,sizeof(Ptr),node_id);
            //     Ptr scopes_alias = get_ticket(scopes_store_id,sizeof(Ptr),node_id);
            //     for(uint32_t i=0;i<nodes.length();i++) {
            //         Node n = Ptr(&types,node_type_id,i,0);
            //         if(!is_live(n.children_ptr())) {resolve_to_col(n).qset(node_children_offset,(void*)&child_alias,sizeof(Ptr));}
            //         if(!is_live(n.quals_ptr())) {resolve_to_col(n).qset(node_quals_offset,(void*)&qual_alias,sizeof(Ptr));}
            //         if(!is_live(n.scopes_ptr())) {resolve_to_col(n).qset(node_scopes_offset,(void*)&scopes_alias,sizeof(Ptr));}
            //     }
            //     print("Purge complete");
            //     // dump_text("\n\n==PURGE COMPLETE==\n\n");
            //     // dump_unit(false);
            //     print("After compaction:\n",unit_info());
            // });
            // add_function("compact_subunit",[this](Context& ctx){
            //     standard_sub_process(ctx);
            //     ColColCol& sub = resolve_to_subunit(ctx.node().getPtr(0));
            //     prepare_subunit_for_compaction(sub);
            //     compact(sub);
            // });

            // add_function("snapshot_subunit",[this](Context& ctx){
            //     standard_sub_process(ctx);
            //     ColColCol* sub = nullptr;
            //     if(ctx.node().c0().type()==ptr_id) {
            //         sub = &resolve_to_subunit(ctx.node().getPtr(0));
            //     } else {
            //         uint32_t index = ctx.node().getInt(0);
            //         sub = subunits.get(index);        
            //     }
            //     string path = ctx.node().getString(1);
            //     CHECK_ERROR("Bad args in snapshot_subunit");
            //     try {
            //         auto out = openWriteStream(path.to_std());
            //         snapshot_colcolcol(out,*sub);
            //         out.close();
            //     } catch(std::exception& e) {
            //         throw_error("script:snapshot_subunit file not found: ",path.to_std());
            //     }
            // });

            add_function("correct_loaded_ptrs",[this](Context& ctx){
                standard_sub_process(ctx);
                Ptr p = ctx.node().getPtr(0);
                ColColCol& sub = resolve_to_subunit(p);
                offset_subunit_ptrs(sub,p.subunit,0);
            });

            add_function("diff_types",[this](Context& ctx){
                standard_sub_process(ctx);
                ColColCol& a = resolve_to_subunit(ctx.node().getPtr(0));
                ColColCol& b = types;

                uint64_t a_size = get_real_size_of_colcolcol(a);
                uint64_t b_size = get_real_size_of_colcolcol(b);
                print("A: ",fmem(a_size)," B: ",fmem(b_size));
                if((a_size-b_size)!=0) {
                    if(a_size>b_size) {
                        print("A is ",fmem(a_size-b_size)," larger than B");
                    } 
                    if(a_size<b_size) {
                        print("B is ",fmem(b_size-a_size)," larger than A");
                    }
                }
                
                ColCol& anodes = a[node_type_id];
                ColCol& bnodes = b[node_type_id];
                
                map<std::string,list<Node>> lookup_nodes_in_b_by_value;
                for(uint32_t i = 0; i < bnodes.length(); i++) {
                    Col& bcol = bnodes[i];
                    if(!bcol.live) continue;

                    Node n = Ptr(&b, node_type_id, i, 0);
                    if(is_live(n.value())) {
                        std::string key = Ptr_to_string(n.value(),n.value().cachelevel);
                        if(lookup_nodes_in_b_by_value.hasKey(key)) {
                            lookup_nodes_in_b_by_value.get(key).push(n);
                        } else {
                            lookup_nodes_in_b_by_value.put(key,{n});
                        }
                    }
                }

                uint32_t a_free = 0;
                uint32_t b_free = 0;
                for(uint32_t i = 0; i < bnodes.length(); i++) {
                    Col& bcol = bnodes[i];
                    if(!bcol.live) b_free++;
                }
                for(uint32_t i = 0; i < anodes.length(); i++) {
                    Col& acol = anodes[i];
                    if(!acol.live) a_free++;
                }
                print("Free nodes, A: ",a_free,"/",anodes.length()," B: ",b_free,"/",bnodes.length());

                ColCol& avals = a[value_type_id];
                ColCol& bvals = b[value_type_id];
                
                print("New live values since snapshot: ");
                for(uint32_t i = 0; i < bvals.length(); i++) {
                    Col& bcol = bvals[i];
                    if(!bcol.live) continue;
                    
                    bool is_new = false;
                    if(i >= avals.length()) {
                        is_new = true;
                    } else {
                        Col& acol = avals[i];
                        if(!acol.live && bcol.live) is_new = true;
                        else if(bcol.gen > acol.gen && bcol.live) is_new = true;
                    }
                    
                    if(is_new) {
                        Value v = Ptr(&b, value_type_id, i, 0);
                        print("  ",value_info(v));
                        if(is_live(v.type_scope())) {
                            print("  declared at: ",node_basic_info_with_position(v.type_scope()));
                        }
                        list<Node> empty_list;
                        list<Node> lookup = lookup_nodes_in_b_by_value.getOrDefault(Ptr_to_string(v,v.cachelevel),empty_list);
                        if(lookup.length()>0) {
                            for(uint32_t j=0;j<lookup.length();j++) {
                                print("LOOKUP ",j,": ");
                                print(node_to_string(lookup[j],2));
                            }
                        }
                    }
                }
            });


            for(int YAPA_level=0;YAPA_level<YAPAs.length();YAPA_level++) {
                for(int y=0;y<YAPAs[YAPA_level].length();y++) {
                    uint32_t id = YAPAs[YAPA_level][y];
                    if(YAPA_level>1) {
                        list<uint32_t> lower_YAPAs = YAPAs[YAPA_level-1];
                        for(int i=0;i<lower_YAPAs.length();i++) {
                            uint32_t lower_id = lower_YAPAs[i];
                            overload_type(id,list<std::string>{".'"+labels[lower_id]+"'(...)","."+labels[lower_id]+"(...)",".'"+labels[lower_id]+"'","."+labels[lower_id]},labels[id]+"_INIT_LOWER",make_global_value(lower_id,sizeof(Ptr)),[this,id,YAPA_level,lower_id](Context& ctx){
                                uint32_t old_type = ctx.node().type();
                                Node right = ctx.node().right();
                                if(!right.children().empty()) {
                                    for(int i=0;i<right.children().length();i++) {
                                        if(right.children()[i].type()==property_id) {right.children()[i].type(init_property_id);}
                                    }
                                }
                                standard_sub_process(ctx);
                                if(ctx.node().type()!=old_type) {standard_process(ctx); return;}
                                Ptr in = ctx.node().left().getPtr();
                                CHECK_ERROR("Bad args in ",labels[id]," init lower");
                                if(!right.children().empty()&&is_live(right.value().data_ptr())) {
                                    right.value().data_col().set(0,&deadptr);
                                }
                                CHECK_ERROR("Failed to clear in ",labels[id]," init lower");
                                Ptr push_to = deadptr;
                                // if(is_YAPA_indirect.get(lower_id)) { //<- [CHECK] older code that may have been  important but is breaking for TObjects
                                //     push_to = resolve_ticket(right,sizeof(Ptr),ptr_id,in);
                                // } else {
                                    push_to = resolve_ticket(right,sizeof(Ptr),lower_id,in); //<- at this point it's just add so not really a point to this
                                // }
                                CHECK_ERROR("Failed to get push to in ",labels[id]," init lower");
                                YAPA_init(push_to,ctx.node().right(),is_YAPA_indirect.get(lower_id));
                                CHECK_ERROR("Failed to init in ",labels[id]," init lower");
                                ctx.node().value().set((void*)&push_to);
                            });
                        }
                    }
                }
            }



            a_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==A STAGE==");
                print(node_to_string(ctx.root()));
            };
            n_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==N STAGE==");
                print(node_to_string(ctx.root()));
            };
            t_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==T STAGE==");
                print(node_to_string(ctx.root()));
            };
            r_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==R STAGE==");
                print(node_to_string(ctx.root()));
            };
            e_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==E STAGE==");
                print(node_to_string(ctx.root()));
            };
            m_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==M STAGE==");
                print(node_to_string(ctx.root()));
            };
            x_handlers[DEBUG_ROOT_id] = [this](Context& ctx){
                print("==X STAGE==");
                print(node_to_string(ctx.node().in_scope()));
            };

            add_function("DEBUG_ROOT_X",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t verbosity = VRB_MODE_DEFAULT;
                if(ctx.node().children().length()>0) {
                    verbosity = ctx.node().getInt(0);
                }
                print(node_to_string(ctx.node().in_scope(),0,0,verbosity));
            });
            add_function("DEBUG_NODE_X",[this](Context& ctx){
                standard_sub_process(ctx);
                uint32_t verbosity = VRB_MODE_DEFAULT;
                if(ctx.node().children().length()>1) {
                    verbosity = ctx.node().getInt(1);
                }
                print(node_to_string(ctx.node().c0(),0,0,verbosity));
            });

            add_function("DEBUG_ROOT_X_BRIEF",[this](Context& ctx){
                print(node_to_string(ctx.node().in_scope(),0,0,VRB_MODE_DEFAULT & ~(VRB_READABLE_CACHE | VRB_QUAL_NODE_MUTE | VRB_QUAL_VALUE_UNMUTE)));
            });
            add_function("DEBUG_ROOT_X_VERBOSE",[this](Context& ctx){
                print(node_to_string(ctx.node().in_scope(),0,0));
            });

            add_function("DEBUG_ROOT_UP",[this](Context& ctx){
                print(node_to_string(ctx.node().in_scope().owner(),0,0));
            });

            x_handlers[make_tokenized_keyword("MISTAKE")] = [this](Context& ctx) {
                char* crashme = nullptr;
                char c = crashme[3];
                print(c);


                // standard_sub_process(ctx);
                // Node node = make_node();
                // int val = ctx.node().children().empty() ? 0 : ctx.node().getInt(0);
                // switch (val) {
                //     case 0: {
                //         print("Live Node, dead Value.");
                //         string value = node.getString();
                //         break;
                //     }
        
                //     case 1: {
                //         print("Missing child.");
                //         string value = node.getString(1);
                //         break;
                //     }
        
                //     case 2: {
                //         print("Child exists, but has no Value.");
                //         Node child = make_node();
                //         node.children().push(child);
                //         string value = node.getString(0);
                //         break;
                //     }
        
                //     case 3: {
                //         print("Value exists, but has no data allocation.");
                //         node.value(make_value(string_id, sizeof(Ptr)));
                //         string value = node.getString();
                //         break;
                //     }
        
                //     case 4: {
                //         print("Data column exists but contains zero elements.");
                //         Value value = make_value(string_id, sizeof(Ptr));
                //         value.init_data();
                //         node.value(value);
                //         string result = node.getString();
                //         break;
                //     }
                // }
            };


            // r_handlers[test_id] = [this](Context& ctx) {
            //     ctx.node().value(make_value(int_id,4));
            // };
            // a_handlers[test_id] = [this](Context& ctx){
            //     print("I'm a test during ",active_stage->label,", looking at my context I see: ");
            //     print(context_trace_to_string(ctx));
            // };
            // x_handlers[test_id] = a_handlers[test_id];
            x_handlers[test_id] = [this](Context& ctx){
                Node node = ctx.left();
                print(node_info(node,1));
                if(is_live(node.value())) {
                    for(int q=0;q<node.value().quals().length();q++) {
                        Node qual = node.value().quals()[q];
                        print("  ",q,": ",node_info(qual,1)," | ",is_true_type.getOrDefault(qual.type(),false)?"Y":"N");
                    }
                }
            };



            add_function("this_scope",[this](Context& ctx){
                Node inscope = ctx.node().in_scope();
                ctx.node().value().set((void*)&inscope);
            },sizeof(Ptr),node_id);

            add_function("STAMP_SOURCE",[this](Context& ctx){

                // Node node = ctx.node().in_scope();
                // float old_at_z = at_z;
                // if(ctx.node().children().length()==1) {
                //     standard_sub_process(ctx);
                //     node = ctx.node().getNode(0);
                //     if(node.z()>0) {
                //         at_z = node.z();
                //     }
                // }

                // writeFile("printout.txt",fnodenet_to_string(node,Stamper{[this](Node n, list<int>& offsets){
                //     std::string to_return = n.name().to_std();
                //     if(n.type()!=0) {
                //         list<char> extra_escapes; 
                //         if(is_live(n.value())&&n.value().type()==string_id) {
                //             if(!n.quals().empty()&&n.quals()[0].name().to_std()=="'") {
                //                 extra_escapes << '\'';
                //             } else {
                //                 extra_escapes << '"';
                //             }
                //         }
                //         std::string nreturn = escape_string(to_return,false,extra_escapes);
                //         //std::string nreturn = "<span class='"+labels[n.type()]+"'>"+to_return+"</span>";
                //         while((int)n.y()>=offsets.length()) {offsets<<0;}
                //         n.x(n.x()+offsets[(int)n.y()]);
                //         offsets[(int)n.y()]+=nreturn.length()-to_return.length();
                //         to_return = nreturn;
                //     }
                //     return to_return;
                // },[this](Node n){
                //     list<Node> stamps;
                //     map<uint64_t,bool> visited;
                //     Log::Line l; l.start();
                //     collect_stamps(n,stamps,visited,false);
                //     stamps.sort([](Node a, Node b){
                //         int ay = (int)a.y(), by = (int)b.y();
                //         if(ay != by) return ay < by;
                //         return (int)a.x() < (int)b.x();
                //     });
                //     return stamps;
                // }}));
                // at_z = old_at_z;
            });

            e_handlers[make_tokenized_keyword("LBF_E")] = [this](Context& ctx){print("Launching blackfeather in e stage"); launch_blackfeather(unit_root);};
            x_handlers[make_tokenized_keyword("LBF_X")] = [this](Context& ctx){print("Launching blackfeather in x stage"); launch_blackfeather(unit_root);};


            x_handlers[invoke_stage_id] = [this](Context& ctx){
                std::string stage_name = ctx.node().name().to_std();
                if(!stages.hasKey(stage_name)) {
                    if(!stages.hasKey(stage_name+"ing")) {
                        print(red("invoke_stage_id:x_handler unknown stage "+stage_name));
                        return;
                    } else {
                        stage_name+="ing";
                    }
                }
                g_ptr<Stage> stage = stages.get(stage_name);
                if(stage_name=="helping") {
                    if(ctx.node().children().length()>0) {
                        ctx.node(ctx.node().c0());
                    }
                    stage->run(ctx.node().type())(ctx);
                    return;
                }

                standard_sub_process(ctx);
                Node left = ctx.node().children()[0];
                if(left.value().type()==node_id) {
                    left = Node(*(Ptr*)left.value().get());
                }
                uint32_t type = left.type();
                if(ctx.node().children().length()>1) {
                    type = ctx.node().getInt(1);
                }
                ctx.node(left);
                // print("Invoking ",node_basic_info(ctx.node())," in ",stage->label," as ",labels[type]);
                stage->run(type)(ctx);
            };
        }

        void lemmatize_stages() {
            for(auto e : stages.entrySet()) {
                std::string label = e.key;
                if(e.key.length()>3 && e.key.substr(e.key.length()-3)=="ing") {
                    label = e.key.substr(0,e.key.length()-3);
                }
                if(!keywords.hasKey(label)) { //to stop double registraion
                    add_alias(label,invoke_stage_id);
                }
            }
        }

        virtual Node process(std::string path) override {
            //Log::Line l; l.start();
            Node root = tokenize(path);
            //print("[",at_z,"] Tokenize: ",ftime(l.end()));
            unit_root = root;
            return root;
        }

        bool post_mortem_printed = false;
        void post_mortem(Node root) {
            if(post_mortem_printed) return; 
            else post_mortem_printed = true;

            print(red("UNIT "+std::to_string(uid)+" FINISHED WITH ERROR IN "+active_stage->label+": "),ERROR_MSG);
            ERROR_FLAG = false;
            launch_blackfeather(root);
            ERROR_FLAG = true;
        }

        Node compile_literal(const std::string& literal) {
            if(literal.empty()) {return deadptr;}
            float old_at_x = at_x; float old_at_y = at_y;
            at_x = 0.0f; at_y =0.0f;
            Node root = tokenize(literal);
            at_x = old_at_x; at_y = old_at_y;
            Node n = root.children()[0];
            if(n.type()==lbracket_id||n.type()==lbrace_id) {
                Stage* old_stage = active_stage;
                compile(root);
                start_logged_stage(x_handlers);
                standard_travel_pass(root);
                end_logged_stage();
                active_stage = old_stage;
                return n;
            } else if(root.children().length()>1) {
                n.type(string_id);
                n.name(literal);
            } else {
                if(n.type()==identifier_id) {
                    n.type(string_id);
                }
            }
            Context ctx = make_root_context(root); ctx.node(n);
            t_handlers.run(n.type())(ctx);
            m_handlers.run(n.type())(ctx);
            x_handlers.run(n.type())(ctx);
            return n;
        }

        void print_stage_header(const std::string& label) {print_and_pause(0.7f,"\n\n\n\n\n\n\n\n=="+label+" STAGE==\n\n\n\n\n\n\n\n");} 

        void compile(Node root, bool prune = true) {
            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            //Log::Line l; l.start();
            start_logged_stage(a_handlers);
            standard_direct_pass(root);
            //print("[",at_z,"] ",active_stage->label,": ",ftime(l.end())); l.start();
            end_logged_stage();
            
            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            lemmatize_stages();
            newline("Resolving keywords");
                a_pass_resolve_keywords(root.children());
            endline();
            for(int i=0;i<root.children().length();i++) {
                place_node_in_scope(root.children()[i],root);
            }

            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            start_logged_stage(n_handlers);
            standard_direct_pass(root);
            //print("[",at_z,"] ",active_stage->label,": ",ftime(l.end())); l.start();
            end_logged_stage();

            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            start_logged_stage(s_handlers);
            standard_direct_pass(root);
            //print("[",at_z,"] ",active_stage->label,": ",ftime(l.end())); l.start();
            end_logged_stage();
            
            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            start_logged_stage(t_handlers);
            standard_resolving_pass(root);
            //print("[",at_z,"] ",active_stage->label,": ",ftime(l.end())); l.start();
            end_logged_stage();

            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            start_logged_stage(r_handlers);
            standard_resolving_pass(root);
            //print("[",at_z,"] ",active_stage->label,": ",ftime(l.end())); l.start();
            end_logged_stage();

            //No E stage for now while testing
            // DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            // start_logged_stage(e_handlers);
            // memory_backwards_pass(root);
            // endline();

            // if(prune) {
            //     newline("Pruning dead nodes");
            //         e_pass_prune_dead(root.children());
            //     endline();
            // }

            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            start_logged_stage(m_handlers);
            memory_backwards_pass(root);
            //print("[",at_z,"] ",active_stage->label,": ",ftime(l.end())); l.start();
            end_logged_stage();
        }
    


        virtual void run(Node root) override {
            compile(root);

            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            //print(node_to_string(root,0,0,true));

            
            start_logged_stage(x_handlers);
            standard_travel_pass(root);
            end_logged_stage();

            // ColCol& npool = types[types.length()-1];
            // auto out = openWriteStream("savetest");
            // snapshot_colcol(out,npool);
            // out.close();
            // auto in = openReadStream("savetest");
            // ColCol newpool = load_snapshot_colcol(in);
            // in.close();
            // dump_pool(newpool,0,false);

            DEBUG_ONLY(if(ERROR_FLAG){post_mortem(root); return;})
            //dump_unit(true);

            //launch_blackfeather(root);
        }


    };
}