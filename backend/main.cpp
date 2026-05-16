// ============================================================
//  Logistics Network Optimizer — Phase 6: FINAL (All Modules)
//
//  WINDOWS Compile:
//    g++ -std=c++17 -O2 -o server main.cpp -lws2_32
//  Run: .\server.exe
// ============================================================

#include "libs/miniserver.h"
#include "libs/json.hpp"
#include "algorithms/sorting.h"
#include "algorithms/graph.h"
#include "algorithms/greedy.h"
#include "algorithms/dp.h"
#include "algorithms/divide_conquer.h"
#include <iostream>
#include <string>
#include <vector>
#include <limits>

using json = nlohmann::json;
using namespace miniserver;

const double INF = std::numeric_limits<double>::infinity();

// ════════════════════════════════════════════════════════════
//  ALL HELPERS (same as phase 5 — condensed)
// ════════════════════════════════════════════════════════════

static std::vector<Package> parsePackages(const json& arr) {
    std::vector<Package> pkgs; int autoId=1;
    for (const auto& p:arr){
        Package pkg;
        pkg.id          = p.contains("id")          ? p["id"].get<int>()                  : autoId;
        pkg.name        = p.contains("name")        ? p["name"].get<std::string>()         : "Pkg-"+std::to_string(autoId);
        pkg.weight      = p.contains("weight")      ? p["weight"].get<double>()            : 0.0;
        pkg.value       = p.contains("value")       ? p["value"].get<double>()             : 0.0;
        pkg.deadline    = p.contains("deadline")    ? p["deadline"].get<int>()             : 99;
        pkg.destination = p.contains("destination") ? p["destination"].get<std::string>()  : "";
        if (p.contains("priority")){
            if (p["priority"].is_number()) pkg.priority=p["priority"].get<int>();
            else { std::string pri=p["priority"].get<std::string>(); pkg.priority=(pri=="High")?3:(pri=="Medium")?2:1; }
        } else pkg.priority=1;
        ++autoId; pkgs.push_back(pkg);
    }
    return pkgs;
}

static json packageToJson(const Package& p){
    std::string ps=(p.priority==3)?"High":(p.priority==2)?"Medium":"Low";
    return json{{"id",p.id},{"name",p.name},{"weight",p.weight},{"value",p.value},
                {"deadline",p.deadline},{"priority",p.priority},{"priority_label",ps},{"destination",p.destination}};
}

static json sortStepToJson(const SortStep& s){
    json j; j["step"]=s.step; j["action"]=s.action;
    if (!s.left.empty()) j["left"]=s.left;
    if (!s.right.empty()) j["right"]=s.right;
    return j;
}

static std::vector<Station> parseStations(const json& body){
    if (body.contains("nodes")&&body["nodes"].is_array()&&!body["nodes"].empty()){
        std::vector<Station> s;
        for (const auto& n:body["nodes"]){
            Station st; st.id=n.contains("id")?n["id"].get<int>():0;
            st.name=n.contains("name")?n["name"].get<std::string>():"Station";
            st.state=n.contains("state")?n["state"].get<std::string>():"";
            st.lat=n.contains("lat")?n["lat"].get<double>():0.0;
            st.lng=n.contains("lng")?n["lng"].get<double>():0.0;
            s.push_back(st);
        }
        return s;
    }
    return getIndianStations();
}

static std::vector<Edge> parseEdges(const json& body){
    if (body.contains("edges")&&body["edges"].is_array()&&!body["edges"].empty()){
        std::vector<Edge> edges;
        for (const auto& e:body["edges"]){
            Edge edge; edge.from=e.contains("from")?e["from"].get<int>():0;
            edge.to=e.contains("to")?e["to"].get<int>():0;
            edge.weight=e.contains("weight")?e["weight"].get<double>():1.0;
            edges.push_back(edge);
        }
        return edges;
    }
    return getIndianEdges();
}

static json stationToJson(const Station& s){return json{{"id",s.id},{"name",s.name},{"state",s.state},{"lat",s.lat},{"lng",s.lng}};}
static json graphStepToJson(const GraphStep& s){json j; j["step"]=s.step; j["action"]=s.action; if(s.node>=0)j["node"]=s.node; if(s.dist>=0)j["dist"]=s.dist; return j;}
static json greedyStepToJson(const GreedyStep& s){json j; j["step"]=s.step; j["action"]=s.action; j["decision"]=s.decision; j["running_value"]=s.running_value; j["running_weight"]=s.running_weight; if(!s.pkg_name.empty())j["pkg_name"]=s.pkg_name; return j;}
static json dpStepToJson(const DPStep& s){json j; j["step"]=s.step; j["action"]=s.action; if(!s.highlight.empty())j["highlight"]=s.highlight; return j;}
static json dcStepToJson(const DCStep& s){json j; j["step"]=s.step; j["action"]=s.action; j["phase"]=s.phase; return j;}

static json greedyResultToJson(const GreedyResult& res){
    json resp; resp["algorithm"]=res.algorithm; resp["status"]="success";
    resp["capacity"]=res.capacity; resp["total_value"]=res.total_value; resp["total_weight"]=res.total_weight; resp["timing_ms"]=res.timing_ms;
    json sa=json::array(); for(const auto& p:res.selected) sa.push_back(packageToJson(p)); resp["selected"]=sa;
    json ra=json::array(); for(const auto& p:res.rejected) ra.push_back(packageToJson(p)); resp["rejected"]=ra;
    json sta=json::array(); for(const auto& s:res.steps) sta.push_back(greedyStepToJson(s)); resp["steps"]=sta;
    if(!res.partial_note.empty()) resp["partial_note"]=res.partial_note;
    return resp;
}

// Helper: Station → Point
static Point stationToPoint(const Station& s){
    return {s.id, s.name, s.state, s.lng, s.lat};
}

// ════════════════════════════════════════════════════════════
//  MAIN
// ════════════════════════════════════════════════════════════
int main(){
    Server svr;

    // ── GET /api/health ──────────────────────────────────────
    svr.Get("/api/health",[](const Request&,Response& res){
        json r; r["status"]="ok"; r["server"]="Logistics Optimizer v6.0 FINAL";
        r["phase"]=6; r["message"]="All 5 modules live!";
        res.set_content(r.dump());
    });

    // ── GET /api/stations ────────────────────────────────────
    svr.Get("/api/stations",[](const Request&,Response& res){
        auto st=getIndianStations(); auto ed=getIndianEdges();
        json r; r["total_stations"]=(int)st.size(); r["total_edges"]=(int)ed.size();
        json sa=json::array(); for(const auto& s:st) sa.push_back(stationToJson(s)); r["stations"]=sa;
        json ea=json::array();
        for(const auto& e:ed) ea.push_back(json{{"from",e.from},{"to",e.to},{"weight",e.weight},{"from_name",st[e.from].name},{"to_name",st[e.to].name}});
        r["edges"]=ea; res.set_content(r.dump());
    });

    // ── POST /api/prioritize (Module 1) ──────────────────────
    svr.Post("/api/prioritize",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body);
            if(!body.contains("packages")||!body["packages"].is_array()||body["packages"].empty()){res.status=400;res.set_content(json{{"error","packages required"}}.dump());return;}
            std::string algo=body.value("algorithm","merge");
            auto pkgs=parsePackages(body["packages"]);
            SortResult result; std::string label;
            if(algo=="quick"){result=runQuickSort(pkgs);label="Quick Sort";}
            else if(algo=="heap"){result=runHeapSort(pkgs);label="Heap Sort";}
            else{result=runMergeSort(pkgs);label="Merge Sort";}
            json r; r["algorithm"]=label; r["status"]="success";
            r["total_packages"]=(int)result.sorted.size();
            r["comparisons"]=result.comparisons; r["swaps"]=result.swaps; r["timing_ms"]=result.timing_ms;
            r["sort_key"]="priority DESC → deadline ASC → value DESC";
            json sa=json::array(); for(const auto& p:result.sorted) sa.push_back(packageToJson(p)); r["sorted_packages"]=sa;
            json sta=json::array(); for(const auto& s:result.steps) sta.push_back(sortStepToJson(s)); r["steps"]=sta;
            res.set_content(r.dump());
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── POST /api/shortest-path (Module 2) ───────────────────
    svr.Post("/api/shortest-path",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body);
            std::string algo=body.value("algorithm","dijkstra"); int src=body.value("source",0); int dst=body.value("target",1);
            auto stations=parseStations(body); auto edges=parseEdges(body);
            int n=(int)stations.size();
            if(src<0||src>=n||dst<0||dst>=n){res.status=400;res.set_content(json{{"error","node id out of range"}}.dump());return;}
            PathResult result=(algo=="bellman_ford")?runBellmanFord(stations,edges,src,dst):runDijkstra(stations,edges,src,dst);
            json r; r["algorithm"]=result.algorithm; r["status"]="success";
            r["source"]=src; r["source_name"]=stations[src].name;
            r["target"]=dst; r["target_name"]=stations[dst].name;
            r["total_cost"]=result.total_cost; r["unit"]="km";
            r["reachable"]=result.reachable; r["comparisons"]=result.comparisons; r["timing_ms"]=result.timing_ms;
            if(result.has_negative_cycle) r["warning"]="Negative cycle detected";
            json pa=json::array(); for(int id:result.path_ids) pa.push_back(stationToJson(stations[id])); r["path"]=pa;
            json pea=json::array();
            for(size_t i=1;i<result.path_ids.size();++i){int u=result.path_ids[i-1],v=result.path_ids[i]; double w=0; for(const auto& e:edges) if((e.from==u&&e.to==v)||(e.from==v&&e.to==u)){w=e.weight;break;} pea.push_back(json{{"from",u},{"to",v},{"from_name",stations[u].name},{"to_name",stations[v].name},{"weight",w}});}
            r["path_edges"]=pea;
            json sta=json::array(); for(const auto& s:result.steps) sta.push_back(graphStepToJson(s)); r["steps"]=sta;
            json asa=json::array(); for(const auto& s:stations) asa.push_back(stationToJson(s)); r["all_stations"]=asa;
            res.set_content(r.dump());
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── POST /api/mst (Module 2) ──────────────────────────────
    svr.Post("/api/mst",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body);
            auto stations=parseStations(body); auto edges=parseEdges(body);
            MSTResult result=runPrimMST(stations,edges);
            json r; r["algorithm"]=result.algorithm; r["status"]="success";
            r["total_weight"]=result.total_weight; r["unit"]="km"; r["timing_ms"]=result.timing_ms;
            json ma=json::array();
            for(const auto& e:result.mst_edges) ma.push_back(json{{"from",e.from},{"to",e.to},{"weight",e.weight},{"from_name",stations[e.from].name},{"to_name",stations[e.to].name},{"from_state",stations[e.from].state},{"to_state",stations[e.to].state}});
            r["mst_edges"]=ma;
            json sta=json::array(); for(const auto& s:result.steps) sta.push_back(graphStepToJson(s)); r["steps"]=sta;
            json asa=json::array(); for(const auto& s:stations) asa.push_back(stationToJson(s)); r["all_stations"]=asa;
            res.set_content(r.dump());
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── POST /api/traversal (Module 2) ───────────────────────
    svr.Post("/api/traversal",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body); std::string algo=body.value("algorithm","bfs"); int src=body.value("source",0);
            auto stations=parseStations(body); auto edges=parseEdges(body);
            int n=(int)stations.size(); if(src<0||src>=n) src=0;
            TraversalResult result=(algo=="dfs")?runDFS(stations,edges,src):runBFS(stations,edges,src);
            json r; r["algorithm"]=result.algorithm; r["status"]="success";
            r["source"]=src; r["source_name"]=stations[src].name;
            r["is_connected"]=result.is_connected; r["timing_ms"]=result.timing_ms;
            json va=json::array(); for(int id:result.visit_order) va.push_back(stationToJson(stations[id])); r["visit_order"]=va;
            json sta=json::array(); for(const auto& s:result.steps) sta.push_back(graphStepToJson(s)); r["steps"]=sta;
            json asa=json::array(); for(const auto& s:stations) asa.push_back(stationToJson(s)); r["all_stations"]=asa;
            res.set_content(r.dump());
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── POST /api/assign-vehicle (Module 3) ──────────────────
    svr.Post("/api/assign-vehicle",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body);
            if(!body.contains("packages")||!body["packages"].is_array()||body["packages"].empty()){res.status=400;res.set_content(json{{"error","packages required"}}.dump());return;}
            std::string strat=body.value("strategy","activity"); double cap=body.value("capacity",100.0);
            auto pkgs=parsePackages(body["packages"]);
            if(strat=="fractional"){
                FractionalResult result=runFractionalKnapsack(pkgs,cap);
                json resp=greedyResultToJson(result);
                json fa=json::array();
                for(const auto& fi:result.items) fa.push_back(json{{"name",fi.pkg.name},{"fraction",fi.fraction},{"taken_weight",fi.taken_weight},{"taken_value",fi.taken_value},{"full_weight",fi.pkg.weight},{"full_value",fi.pkg.value}});
                resp["fractional_items"]=fa; res.set_content(resp.dump());
            } else if(strat=="job_schedule"){
                res.set_content(greedyResultToJson(runJobScheduling(pkgs,cap)).dump());
            } else {
                res.set_content(greedyResultToJson(runActivitySelection(pkgs,cap)).dump());
            }
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── POST /api/optimal-cost (Module 4) ────────────────────
    svr.Post("/api/optimal-cost",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body); std::string algo=body.value("algorithm","knapsack");
            if(algo=="knapsack"){
                if(!body.contains("packages")||!body["packages"].is_array()||body["packages"].empty()){res.status=400;res.set_content(json{{"error","packages required"}}.dump());return;}
                int cap=body.value("capacity",30);
                KnapsackResult result=runKnapsack(parsePackages(body["packages"]),cap);
                json r; r["algorithm"]="0/1 Knapsack DP"; r["status"]="success";
                r["capacity"]=cap; r["dp_value"]=result.dp_value; r["greedy_value"]=(int)result.greedy_value;
                r["verdict"]=result.verdict; r["timing_ms"]=result.timing_ms;
                json dsa=json::array(); for(const auto& p:result.dp_selected) dsa.push_back(packageToJson(p)); r["dp_selected"]=dsa;
                json gsa=json::array(); for(const auto& p:result.greedy_selected) gsa.push_back(packageToJson(p)); r["greedy_selected"]=gsa;
                json dta=json::array(); for(const auto& row:result.dp_table){json rr=json::array(); for(int v:row) rr.push_back(v); dta.push_back(rr);} r["dp_table"]=dta;
                json sta=json::array(); for(const auto& s:result.steps) sta.push_back(dpStepToJson(s)); r["steps"]=sta;
                res.set_content(r.dump());
            } else if(algo=="floyd"){
                auto stations=getIndianStations(); auto edges=getIndianEdges();
                int n=10; std::vector<std::string> names; for(int i=0;i<n;++i) names.push_back(stations[i].name);
                std::vector<std::vector<double>> mat(n,std::vector<double>(n,INF));
                for(int i=0;i<n;++i) mat[i][i]=0;
                for(const auto& e:edges) if(e.from<n&&e.to<n){mat[e.from][e.to]=std::min(mat[e.from][e.to],e.weight); mat[e.to][e.from]=std::min(mat[e.to][e.from],e.weight);}
                FloydResult result=runFloydWarshall(names,mat);
                json r; r["algorithm"]="Floyd-Warshall"; r["status"]="success"; r["n"]=n; r["timing_ms"]=result.timing_ms;
                r["best_src"]=result.best_src; r["best_dst"]=result.best_dst;
                r["best_dist"]=(result.best_dist<INF)?(int)result.best_dist:0;
                r["best_src_name"]=names[result.best_src]; r["best_dst_name"]=names[result.best_dst];
                if(result.has_negative_cycle) r["warning"]="Negative cycle";
                json dm=json::array();
                for(int i=0;i<n;++i){json row=json::array(); for(int j=0;j<n;++j) row.push_back(result.dist[i][j]<INF?(int)result.dist[i][j]:-1); dm.push_back(row);}
                r["distance_matrix"]=dm; r["node_names"]=names;
                json sp=json::array();
                std::vector<std::pair<int,int>> pairs={{0,9},{0,3},{2,9},{1,4}};
                for(auto [s,d]:pairs){auto path=floydPath(result,s,d); if(!path.empty()){std::string ps; for(size_t i=0;i<path.size();++i){if(i) ps+=" → "; ps+=names[path[i]];} int cost=(result.dist[s][d]<INF)?(int)result.dist[s][d]:-1; sp.push_back(json{{"from",names[s]},{"to",names[d]},{"path",ps},{"cost",cost}});}}
                r["sample_paths"]=sp;
                json sta=json::array(); for(const auto& s:result.steps) sta.push_back(dpStepToJson(s)); r["steps"]=sta;
                res.set_content(r.dump());
            } else if(algo=="multistage"){
                auto nodes=getDefaultMSNodes(); auto edges=getDefaultMSEdges();
                MultiStageResult result=runMultiStageDP(nodes,edges,0,10);
                json r; r["algorithm"]="Multi-Stage DP"; r["status"]="success";
                r["min_cost"]=(int)result.min_cost; r["num_stages"]=result.num_stages; r["timing_ms"]=result.timing_ms;
                json pa=json::array(); for(size_t i=0;i<result.path.size();++i) pa.push_back(json{{"id",result.path[i]},{"name",result.path_names[i]},{"stage",nodes[result.path[i]].stage}}); r["path"]=pa;
                json na=json::array(); for(const auto& nd:nodes) na.push_back(json{{"id",nd.id},{"stage",nd.stage},{"name",nd.name}}); r["nodes"]=na;
                json ea=json::array(); for(const auto& e:edges) ea.push_back(json{{"from",e.from},{"to",e.to},{"cost",(int)e.cost},{"from_name",nodes[e.from].name},{"to_name",nodes[e.to].name}}); r["edges"]=ea;
                json sta=json::array(); for(const auto& s:result.steps) sta.push_back(dpStepToJson(s)); r["steps"]=sta;
                res.set_content(r.dump());
            } else {
                res.status=400; res.set_content(json{{"error","Use: knapsack, floyd, multistage"}}.dump());
            }
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── POST /api/scale  ← PHASE 6: REAL D&C ────────────────
    svr.Post("/api/scale",[](const Request& req,Response& res){
        try{
            json body=json::parse(req.body);
            std::string algo=body.value("algorithm","sort");

            // ── D&C MERGE SORT ────────────────────────────────
            if(algo=="sort"){
                if(!body.contains("packages")||!body["packages"].is_array()||body["packages"].empty()){
                    res.status=400; res.set_content(json{{"error","packages required for sort"}}.dump()); return;
                }
                auto pkgs=parsePackages(body["packages"]);
                DCSortResult result=runDCMergeSort(pkgs);
                json r; r["algorithm"]="D&C Merge Sort"; r["status"]="success";
                r["total_packages"]=(int)result.sorted.size();
                r["comparisons"]=result.comparisons; r["depth"]=result.depth;
                r["recurrence"]=result.recurrence; r["complexity"]=result.complexity;
                r["timing_ms"]=result.timing_ms;
                json sa=json::array(); for(const auto& p:result.sorted) sa.push_back(packageToJson(p)); r["sorted_packages"]=sa;
                json sta=json::array(); for(const auto& s:result.steps) sta.push_back(dcStepToJson(s)); r["steps"]=sta;
                res.set_content(r.dump());

            // ── CLOSEST PAIR ──────────────────────────────────
            } else if(algo=="closest_pair"){
                auto stations=getIndianStations();
                std::vector<Point> pts;
                for(const auto& s:stations) pts.push_back(stationToPoint(s));
                ClosestPairResult result=runClosestPair(pts);
                json r; r["algorithm"]="Closest Pair (D&C)"; r["status"]="success";
                r["distance_km"]=(int)result.distance;
                r["recurrence"]=result.recurrence; r["complexity"]=result.complexity;
                r["timing_ms"]=result.timing_ms;
                r["point1"]=json{{"id",result.p1.id},{"name",result.p1.name},{"state",result.p1.state},{"lat",result.p1.y},{"lng",result.p1.x}};
                r["point2"]=json{{"id",result.p2.id},{"name",result.p2.name},{"state",result.p2.state},{"lat",result.p2.y},{"lng",result.p2.x}};
                json sta=json::array(); for(const auto& s:result.steps) sta.push_back(dcStepToJson(s)); r["steps"]=sta;
                // All stations for map
                json asa=json::array(); for(const auto& s:stations) asa.push_back(stationToJson(s)); r["all_stations"]=asa;
                res.set_content(r.dump());

            // ── ZONE DIVISION ─────────────────────────────────
            } else if(algo=="zone_divide"){
                int numZones=body.value("num_zones",4);
                auto stations=getIndianStations();
                std::vector<Point> pts;
                for(const auto& s:stations) pts.push_back(stationToPoint(s));
                ZoneDivisionResult result=runZoneDivision(pts,numZones);
                json r; r["algorithm"]="Zone Division (D&C)"; r["status"]="success";
                r["num_zones"]=result.num_zones; r["recurrence"]=result.recurrence;
                r["complexity"]=result.complexity; r["timing_ms"]=result.timing_ms;

                // Zone colors for frontend
                std::vector<std::string> colors={"#3a6fd8","#7c5cfc","#f59e0b","#34d399",
                                                  "#f87171","#22d3ee","#a855f7","#fb923c"};
                json za=json::array();
                for(int i=0;i<(int)result.zones.size();++i){
                    const auto& z=result.zones[i];
                    json zj; zj["id"]=z.id; zj["name"]=z.name;
                    zj["color"]=colors[i%colors.size()];
                    zj["station_count"]=(int)z.stations.size();
                    zj["bounds"]=json{{"min_lat",z.min_lat},{"max_lat",z.max_lat},{"min_lng",z.min_lng},{"max_lng",z.max_lng}};
                    json sts=json::array();
                    for(const auto& p:z.stations) sts.push_back(json{{"id",p.id},{"name",p.name},{"state",p.state},{"lat",p.y},{"lng",p.x}});
                    zj["stations"]=sts;
                    za.push_back(zj);
                }
                r["zones"]=za;
                json sta=json::array(); for(const auto& s:result.steps) sta.push_back(dcStepToJson(s)); r["steps"]=sta;
                res.set_content(r.dump());

            } else {
                res.status=400; res.set_content(json{{"error","Use: sort, closest_pair, zone_divide"}}.dump());
            }
        }catch(const std::exception& e){res.status=400;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── GET /api/benchmark  ← PHASE 6: REAL TIMINGS ─────────
    svr.Get("/api/benchmark",[](const Request&,Response& res){
        try{
            BenchmarkResult result=runBenchmark();
            json r; r["status"]="success"; r["message"]="Real benchmark timings on n=100/1000/10000";
            r["merge_sort"]=json{{"n100",result.merge_sort.n100},{"n1000",result.merge_sort.n1000},{"n10000",result.merge_sort.n10000}};
            r["quick_sort"]=json{{"n100",result.quick_sort.n100},{"n1000",result.quick_sort.n1000},{"n10000",result.quick_sort.n10000}};
            r["heap_sort"] =json{{"n100",result.heap_sort.n100}, {"n1000",result.heap_sort.n1000}, {"n10000",result.heap_sort.n10000}};
            r["dc_merge"]  =json{{"n100",result.dc_merge.n100},  {"n1000",result.dc_merge.n1000},  {"n10000",result.dc_merge.n10000}};
            res.set_content(r.dump());
        }catch(const std::exception& e){res.status=500;res.set_content(json{{"error",e.what()}}.dump());}
    });

    // ── Start ─────────────────────────────────────────────────
    std::cout<<"\n"
             <<"==================================================\n"
             <<"  Logistics Optimizer -- Phase 6 FINAL SERVER\n"
             <<"  Listening at : http://localhost:8080\n"
             <<"==================================================\n\n"
             <<"  ALL MODULES LIVE:\n"
             <<"  Module 1: POST /api/prioritize\n"
             <<"  Module 2: POST /api/shortest-path\n"
             <<"            POST /api/mst\n"
             <<"            POST /api/traversal\n"
             <<"            GET  /api/stations\n"
             <<"  Module 3: POST /api/assign-vehicle\n"
             <<"  Module 4: POST /api/optimal-cost\n"
             <<"  Module 5: POST /api/scale\n"
             <<"            GET  /api/benchmark\n\n"
             <<"  Press Ctrl+C to stop.\n\n";

    svr.listen("0.0.0.0",8080);
    return 0;
}