
BidBots:
A system for coordonating robot workers in a warehouse.

The Goal of this project is to create an efficient and robust auction based system for the retreival of products from the warehouse.

It will consist of 4 types of clients:
Client type 1 - The server, this one will cordonate the work of all the robots. It sends the job for auction with the workers, and picks the best offer.
            It will also have to handle cases where a robot dies during its job, so it can re asign that job to another robot.

Client type 2 - The robot worker. Will await for the auction from the server, and will bid until the auction is over or until it will recieve the job.
                If it gets the job, it will go ahead and do it.
                Robots will send hearbeat signals to the server periodically, to maintain contact and to be able to re asign the job in case it was lost.

Client type 3 - The client which sends the work to the server.

Client type 4 - The client which visualises graphically the robots at work.


# Protocol:

## Connection process:

Each client sends a connect request to the server.

The server accepts and it spanws a new thread.


In the thread: Check the hello message:

Each client sends their own HELLO message:

``` HELLO <type = ROBOT|VISUAL|ORDER> <id>```

Call the correct function according to the type.

If this client is type ORDER, and its the first of it's kind, then spawn a organiser thread.

(Only one organiser thread will be needed)


## Work based on client type:

### Order Client:

client sends to server: PLACE <product_name> <dest_x,dest_y>

The order thread then does a query to look up the coords of that product name. It takes them and appends them to a list of coords, which it then adds to the shared state buffer, triggering an auction event (Which will be handled by the Organiser Thread)

When the order is done, the robot sends to their robot thread the sucess status,

and then the robot thread updates the shared state, which the order client's thread always checks.

When the state has been modified to be "success" then it will communicate that to the order client, awaiting further instructions.

server sends to client: SUCCESS <product_name> is at <dest_x,dest_y>



### Robot Client:

Client sends to server: HELLO ROBOT <id>

Server creates new thread and assings it the correct handler function.

Robot awaits instruction, every second it sends: HEARTBEAT <batterry_level> <position>

It listens to the server (the organiser thread) for an auction:

``` AUCTION START <auction_id> <nr_of_coords> <dest_x,dest_y>```
``` <x1,y1>```
``` <x2,y2>```
```.........```
``` <xn,yn>```


The list of coordonates represents the possible places the item is held in.

Each robot reads that, computes if it has enough battery to go there, and computes the time it would take to get there.


Then each robot sends to the server:

BID <auction_id> <time> <xi,yi>

The server (organiser thread) will then process the entries and save the one with the smallest ETA, then send to the robot_id which can deliver it the quickest:

AWARD <auction_id> <xi,yi>


When the robot gets award it goes ahead and computes the path.

The robot will keep contact with the server by sending it:

HEARTBEAT <batterry_level> <position>

But it shall also reserve its path in space time:

RESERVE <nr_of_cells_reserved>
<x1,y1,t1>
<x2,y2,t2>
<x3,y3,t3>
.........
<x4,y4,t4>

(TODO: Keep reading the research paper to see the sliding window approach)
(Need to see how robots compute their paths, while taking into considerations the other blocked paths)




