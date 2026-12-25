#include "../src/runtime/value.h"
#include <stdio.h>
#include <string.h>
#define CHECK(c,m) do{if(!(c)){fprintf(stderr,"object runtime test failed: %s\n",m);return 1;}}while(0)
static Value object_value(Object *o){Value v={.type=VALUE_OBJECT,.object=o};return v;}
int main(void){
 Object *o=object_create();CHECK(o,"create empty object");Value out;
 Value str={.type=VALUE_STRING,.string="hello"},num={.type=VALUE_NUMBER,.number=22},yes={.type=VALUE_BOOL,.number=1},nil={.type=VALUE_NULL};
 char key[]="name";CHECK(object_set(o,key,str),"store string");key[0]='X';CHECK(object_get(o,"name",&out)&&!strcmp(out.string,"hello"),"owned key and string lookup");value_free(out);
 Value fn={.type=VALUE_FUNCTION,.function=(void*)1};
 CHECK(object_set(o,"age",num)&&object_set(o,"active",yes)&&object_set(o,"nothing",nil)&&object_set(o,"callback",fn),"store scalar types");
 CHECK(object_get(o,"age",&out)&&out.number==22,"get number");value_free(out);CHECK(object_get(o,"active",&out)&&out.number==1,"get boolean");value_free(out);CHECK(object_get(o,"nothing",&out)&&out.type==VALUE_NULL,"get null");value_free(out);CHECK(object_get(o,"callback",&out)&&out.type==VALUE_FUNCTION&&out.function==fn.function,"get function value");value_free(out);
 Value newer={.type=VALUE_NUMBER,.number=23};CHECK(object_set(o,"age",newer)&&object_get(o,"age",&out)&&out.number==23,"update key");value_free(out);
 Object *child=object_create();CHECK(child,"create nested object");Value cv=object_value(child);CHECK(object_set(o,"child",cv),"store object value");value_free(cv);CHECK(object_get(o,"child",&out)&&out.type==VALUE_OBJECT,"get nested object");value_free(out);
 CHECK(!object_get(o,"missing",&out),"missing key result");CHECK(!object_set(o,NULL,num),"null key rejected");
 Array *a=array_create();CHECK(a,"create array value");Value av={.type=VALUE_ARRAY,.array=a};CHECK(object_set(o,"array",av),"store array");value_free(av);Value copied=value_copy(object_value(o));value_free(object_value(o));CHECK(object_get(copied.object,"array",&out)&&out.type==VALUE_ARRAY,"object retained after copied reference release");value_free(out);value_free(copied);o=NULL;
 Object *left=object_create(),*right=object_create();Value rv=object_value(right),lv=object_value(left);CHECK(object_set(left,"right",rv),"first edge");CHECK(!object_set(right,"left",lv),"reject indirect object cycle");value_free(rv);value_free(lv);
 Object *cycle=object_create();Array *holder=array_create();Value cycobj=object_value(cycle),arr={.type=VALUE_ARRAY,.array=holder};CHECK(array_push(holder,cycobj),"array stores object");CHECK(!object_set(cycle,"array",arr),"reject cross-type cycle");value_free(cycobj);value_free(arr);
 Array *back_array=array_create();Object *back_object=object_create();CHECK(back_array&&back_object,"create reverse cross-type cycle values");Value back_ref={.type=VALUE_ARRAY,.array=back_array},object_ref=object_value(back_object);CHECK(object_set(back_object,"back",back_ref),"object points to array before insertion");CHECK(!array_push(back_array,object_ref),"array rejects object that points back to it");value_free(back_ref);value_free(object_ref);
 puts("Object Runtime tests passed.");return 0;
}
