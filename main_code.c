#include <stdio.h>
#include <string.h>
#include <time.h>

//=== STRUCTURES ===

typedef struct {
    char username[64];
    char password[64];
} User;

typedef struct {
    int id;             
    char name[64];      
    float price;        
    int stock;      
} Product;

typedef struct {
    int product_id;
    int quantity;
} CartItem;

typedef struct {
    int order_id;
    char username[64];
    int product_id;
    int quantity;
    float total_price;
} Order;


//=== CART ===

CartItem cart[100];
int cart_size = 0;

//=== ORDER FUNCTIONS ===

int save_order(Order *o) {
    FILE *fp = fopen("orders.dat", "ab");
    if (!fp) {
        printf("Error: could not open orders.dat\n");
        return 0;
    }
    size_t written = fwrite(o, sizeof(Order), 1, fp);
    fclose(fp);
    return written == 1;
}

void log_purchase(Order *o) {
    FILE *fp = fopen("log.txt", "a");
    if (!fp) {
        printf("Error opening log file.\n");
        return;
    }
    time_t now = time(NULL);
    fprintf(fp, "OrderID: %d | User: %s | ProductID: %d | Qty: %d | Total: %.2f | Time: %s",
            o->order_id, o->username, o->product_id, o->quantity, o->total_price, ctime(&now));
    fclose(fp);
}


//=== PRODUCT FUNCTIONS ===

int add_product(Product *p) {
    FILE *fp = fopen("products.dat", "ab");
    if (!fp) {
        printf("Error: could not open products.dat file\n");
        return 0;
    }
    size_t written = fwrite(p, sizeof(Product), 1, fp);
    fclose(fp);
    return written == 1;
}


void list_products() {
    FILE *fp = fopen("products.dat", "rb");
    if (!fp) {
        printf("No products available.\n");
        return;
    }
    Product p;
    printf("\n==== PRODUCT LIST ====\n");
    while (fread(&p, sizeof(Product), 1, fp) == 1) {
        printf("ID: %d | Name: %s | Price: %.2f | Stock: %d\n",
               p.id, p.name, p.price, p.stock);
    }
    fclose(fp);
}

int remove_product(int id) {
    FILE *fp = fopen("products.dat", "rb");
    FILE *temp = fopen("temp.dat", "wb");
    if (!fp || !temp) {
        printf("Error opening files.\n");
        return 0;
    }

    Product p;
    int found = 0;
    while (fread(&p, sizeof(Product), 1, fp) == 1) {
        if (p.id == id) {
            found = 1; // skip this product
        } else {
            fwrite(&p, sizeof(Product), 1, temp);
        }
    }

    fclose(fp);
    fclose(temp);
    remove("products.dat");
    rename("temp.dat", "products.dat");

    return found;
}


//=== CART FUNCTIONS ===

void add_to_cart(int product_id, int quantity) {
    FILE *fp = fopen("products.dat", "rb");
    if (!fp) {
        printf("No products available.\n");
        return;
    }
    Product p;
    int found = 0;
    while (fread(&p, sizeof(Product), 1, fp) == 1) {
        if (p.id == product_id) {
            found = 1;
            break;
        }
    }
    fclose(fp);

    if (!found) {
        printf("Product not found.\n");
        return;
    }

    
    cart[cart_size].product_id = product_id;
    cart[cart_size].quantity = quantity;
    cart_size++;
    printf("Added to cart: Product ID %d, Quantity %d\n", product_id, quantity);
}


void view_cart() {
    if (cart_size == 0) {
        printf("Cart is empty.\n");
        return;
    }
    FILE *fp = fopen("products.dat", "rb");
    if (!fp) {
        printf("Error opening products file.\n");
        return;
    }
    printf("\n==== CART CONTENTS ====\n");
    float grand_total = 0.0f;
    for (int i = 0; i < cart_size; i++) {
        Product p;
        rewind(fp);
        int found = 0;
        while (fread(&p, sizeof(Product), 1, fp) == 1) {
            if (p.id == cart[i].product_id) {
                float line_total = p.price * cart[i].quantity;
                grand_total += line_total;
                printf("%d) ID: %d | Name: %s | Price: %.2f | Quantity: %d | Line total: %.2f\n",
                       i+1, p.id, p.name, p.price, cart[i].quantity, line_total);
                found = 1;
                break;
            }
        }
        if (!found) {
            printf("%d) ID: %d | (product no longer exists)\n", i+1, cart[i].product_id);
        }
    }
    fclose(fp);
    printf("Grand total (current cart): %.2f\n", grand_total);
}



void remove_from_cart(int product_id) {
    if (cart_size == 0) {
        printf("Cart is empty.\n");
        return;
    }

    int found = 0;
    for (int i = 0; i < cart_size; i++) {
        if (cart[i].product_id == product_id) {
            found = 1;

            for (int j = i; j < cart_size - 1; j++) {
                cart[j] = cart[j + 1];
            }

            cart_size--;
            printf("Removed product %d from cart.\n", product_id);
            break;
        }
    }

    if (!found) {
        printf("Product %d not found in cart.\n", product_id);
    }
}


void checkout(char *username) {
    if (cart_size == 0) {
        printf("Cart is empty.\n");
        return;
    }
    FILE *fp = fopen("products.dat", "rb+");
    if (!fp) {
        printf("Error opening products file.\n");
        return;
    }
    float total = 0;
    static int order_id_counter = 1;   // simple counter

    for (int i = 0; i < cart_size; i++) {
        Product p;
        rewind(fp);
        while (fread(&p, sizeof(Product), 1, fp) == 1) {
            if (p.id == cart[i].product_id) {
                if (p.stock >= cart[i].quantity) {
                    float item_total = p.price * cart[i].quantity;
                    total += item_total;
                    p.stock -= cart[i].quantity;
                    fseek(fp, -sizeof(Product), SEEK_CUR);
                    fwrite(&p, sizeof(Product), 1, fp);

                    Order o;
                    o.order_id = order_id_counter++;
                    strcpy(o.username, username);
                    o.product_id = p.id;
                    o.quantity = cart[i].quantity;
                    o.total_price = item_total;

                    save_order(&o);
                    log_purchase(&o);
                } else {
                    printf("Not enough stock for product %s\n", p.name);
                }
                break;
            }
        }
    }
    fclose(fp);
    printf("Checkout complete. Total = %.2f\n", total);
    cart_size = 0; // empty cart after checkout
}


//=== ADMIN FUNCTIONS ===

int admin_login()
{
    char user[64], pass[64];
    printf("Admin username: ");
    scanf(" %63s",user);
    printf("Admin password: ");
    scanf(" %63s",pass);
    
    if (strcmp(user,"admin")==0 && strcmp(pass,"admin123")==0)
    {
        printf("Admin login sucessful.\n");
        return 1;
    }
    else 
    {
        printf("Admin login failed.\n");
        return 0;
    }
    
}


int admin_menu() {
    int choice;
    while (1) {
        printf("\n==== ADMIN MENU ====\n");
        printf("1. Add Product\n");
        printf("2. List Products\n");
        printf("3. Remove Product\n");
        printf("0. Logout\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        if (choice == 0) break;
        else if (choice == 1) {
            Product p;
            printf("Enter Product ID: ");
            scanf("%d", &p.id);
            printf("Enter Product Name: ");
            scanf(" %[^\n]", p.name);
            printf("Enter Price: ");
            scanf("%f", &p.price);
            printf("Enter Stock: ");
            scanf("%d", &p.stock);

            if (add_product(&p)){
                printf("Product added successfully.\n");
            }
            else{
                printf("Error adding product.\n");
            }
        }
        else if (choice == 2) {
            list_products();
        }
        else if (choice == 3) {
            int id;
            printf("Enter Product ID to remove: ");
            scanf("%d", &id);
            if (remove_product(id))
            {
                printf("Product removed.\n");
            }
            
            else{
                printf("Product not found.\n");
            }
            
        }
        else {
            printf("Invalid choice!\n");
        }
    }
    return 0;
}


//=== USER FUNCTIONS ===

int user_exists(char *uname)
{
    FILE *fp = fopen("user.dat", "rb");   
    if (!fp) {
        
        return 0;
    }
    User u;
    while(fread(&u,sizeof(User),1,fp)==1)
    {
        if(strcmp(u.username,uname)==0)
        {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}


int save_user(User *u) {
    FILE *fp = fopen("user.dat", "ab");   
    if (!fp) {
        printf("Error: could not open %s\n", "user.dat");
        return 0;
    }
    size_t written = fwrite(u, sizeof(User), 1, fp);
    fclose(fp);
    return written == 1;   
}


int user_register_menu() {
    User u;
    printf("\n==== REGISTER MENU ====\n");

    printf("Choose a Username: ");
    scanf(" %63s", u.username);

    if (user_exists(u.username)) {
        printf("Username already exists. Try another.\n");
        return 0;   
    }

    printf("Choose a Password: ");
    scanf(" %63s", u.password);

    if (save_user(&u)) {
        printf("Registration Successful.\n");
        return 1;
    } else {
        printf("Error saving user.\n");
        return 0;
    }
}


int user_login()
{
    char uname[64],pass[64];
    printf("=== USER LOGIN ===\n");
    printf("Enter the Username: ");
    scanf(" %63s", uname);
    printf("Enter the Password: ");
    scanf(" %63s", pass);
    
    
    FILE *fp=fopen("user.dat","rb");
    if (!fp){
        printf("No users registered yet.\n");
        return 0;
    }
    
    User u;
    while(fread(&u,sizeof(User),1,fp)==1){
        if(strcmp(u.username,uname)==0 && strcmp(u.password,pass)==0){
            printf("\nLOGIN SUCCESSFUL!\n\n");
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    printf("\nLOGIN FAILED!!!\n\n");
    return 0;
    
}


int user_menu()
{
    int choice;
    while (1) {
        printf("\n==== USER MENU ====\n");
        printf("1. Browse Products\n");
        printf("2. Add to Cart\n");
        printf("3. View Cart\n");
        printf("4. Remove from Cart\n");
        printf("5. Checkout\n");
        printf("0. Logout\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        if (choice == 0) {
            printf("Logging out...\n");
            break;
        }
        else if (choice == 1) {
            list_products();
        }
        else if (choice == 2) {
            int id, qty;
            printf("Enter Product ID: ");
            scanf("%d", &id);
            printf("Enter Quantity: ");
            scanf("%d", &qty);
            add_to_cart(id, qty);
        }
        else if (choice == 3) {
            view_cart();
        } 
        else if (choice == 4) {
            int id;
            printf("Enter Product ID to remove: ");
            scanf("%d", &id);
            remove_from_cart(id);
        }
        else if (choice == 5) {
            char uname[64];
            printf("Enter your username again to confirm: ");
            scanf(" %63s", uname);
            checkout(uname);
        }

        else {
            printf("Invalid choice!\n");
        }
    }
    return 0;    
}


//=== MAIN MENU ===

int main_menu()
{
    while (1)
    {
        printf("======= E-COMMERCE BACKEND ========\n");
        printf("============ MAIN MENU ============\n");
        printf("CHOOSE FROM: \n");
        printf("1. ADMIN LOGIN \n");
        printf("2. USER REGISTER\n");
        printf("3. USER LOGIN\n");
        printf("0. EXIT \n");
        printf("ENTER YOUR CHOICE :");
        int choice;
        scanf("%d",&choice);
        
        if(choice == 0)
        {
            printf("\n\nGoodbye.\n\n\n\n\n");
            return 0;
        }
        else if(choice ==1)
        {
            if (admin_login()) 
            {
                admin_menu();
            }
        }
        else if(choice ==2)
        {
            user_register_menu();        
        }
        
        else if(choice ==3)
        {
            if (user_login()) 
            {
                user_menu();
            }       
        }
        
        
        else 
        {
            printf("INVALID CHOICE !!!\n\n\n");
        }
        
    }
}


//=== MAIN FUNCTION ===

int main() {
    main_menu();

    return 0;
}